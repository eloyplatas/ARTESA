/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <climits>
#include <fstream>
#include <sstream>

#include <glib.h>

#include "ai/bpe_tokenizer.h"

using namespace ArtesaAI;

namespace {

void
append_utf8 (std::string& s, uint32_t c)
{
	char buf[8];
	int  n = g_unichar_to_utf8 ((gunichar)c, buf);
	s.append (buf, n);
}

/* The JSON string at p (after its opening quote): unescape until the
 * closing quote. */
bool
json_string (std::string const& j, size_t& p, std::string& out)
{
	out.clear ();
	while (p < j.size ()) {
		char c = j[p++];
		if (c == '"') {
			return true;
		}
		if (c != '\\') {
			out += c;
			continue;
		}
		if (p >= j.size ()) {
			return false;
		}
		char e = j[p++];
		switch (e) {
			case '"': out += '"'; break;
			case '\\': out += '\\'; break;
			case '/': out += '/'; break;
			case 'b': out += '\b'; break;
			case 'f': out += '\f'; break;
			case 'n': out += '\n'; break;
			case 'r': out += '\r'; break;
			case 't': out += '\t'; break;
			case 'u': {
				if (p + 4 > j.size ()) {
					return false;
				}
				uint32_t cp = (uint32_t)strtoul (j.substr (p, 4).c_str (), 0, 16);
				p += 4;
				/* surrogate pair */
				if (cp >= 0xD800 && cp <= 0xDBFF && p + 6 <= j.size () && j[p] == '\\' && j[p + 1] == 'u') {
					uint32_t lo = (uint32_t)strtoul (j.substr (p + 2, 4).c_str (), 0, 16);
					if (lo >= 0xDC00 && lo <= 0xDFFF) {
						cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
						p += 6;
					}
				}
				append_utf8 (out, cp);
				break;
			}
			default: return false;
		}
	}
	return false;
}

enum CharClass { Letter, Number, Space, Other };

CharClass
char_class (gunichar c)
{
	switch (g_unichar_type (c)) {
		case G_UNICODE_UPPERCASE_LETTER:
		case G_UNICODE_LOWERCASE_LETTER:
		case G_UNICODE_TITLECASE_LETTER:
		case G_UNICODE_MODIFIER_LETTER:
		case G_UNICODE_OTHER_LETTER:
			return Letter;
		case G_UNICODE_DECIMAL_NUMBER:
		case G_UNICODE_LETTER_NUMBER:
		case G_UNICODE_OTHER_NUMBER:
			return Number;
		default:
			break;
	}
	return g_unichar_isspace (c) ? Space : Other;
}

} // namespace

BPETokenizer::BPETokenizer ()
	: _bos (0), _eos (2), _pad (1), _unk (3)
{
	/* GPT-2's bytes_to_unicode: printable bytes stand for themselves, the
	 * others are shifted to 256 + n, in byte order */
	int n = 0;
	for (int b = 0; b < 256; ++b) {
		bool const printable = (b >= '!' && b <= '~') || (b >= 0xA1 && b <= 0xAC) || (b >= 0xAE && b <= 0xFF);
		_byte_char[b].clear ();
		append_utf8 (_byte_char[b], printable ? (uint32_t)b : (uint32_t)(256 + n));
		if (!printable) {
			++n;
		}
	}
}

bool
BPETokenizer::load (std::string const& vocab_json, std::string const& merges_txt, std::string& error)
{
	std::ifstream vf (vocab_json, std::ios::binary);
	if (!vf) {
		error = "cannot read " + vocab_json;
		return false;
	}
	std::stringstream ss;
	ss << vf.rdbuf ();
	std::string const j = ss.str ();

	_vocab.clear ();
	size_t p = j.find ('{');
	if (p == std::string::npos) {
		error = vocab_json + " is not a JSON object";
		return false;
	}
	++p;
	std::string key;
	while (true) {
		p = j.find_first_of ("\"}", p);
		if (p == std::string::npos) {
			error = vocab_json + ": unexpected end";
			return false;
		}
		if (j[p] == '}') {
			break;
		}
		++p;
		if (!json_string (j, p, key)) {
			error = vocab_json + ": bad string";
			return false;
		}
		p = j.find (':', p);
		if (p == std::string::npos) {
			error = vocab_json + ": missing ':'";
			return false;
		}
		++p;
		char* end   = 0;
		long  v     = strtol (j.c_str () + p, &end, 10);
		p           = end - j.c_str ();
		_vocab[key] = v;
	}

	std::ifstream mf (merges_txt);
	if (!mf) {
		error = "cannot read " + merges_txt;
		_vocab.clear ();
		return false;
	}
	_ranks.clear ();
	std::string line;
	int         rank = 0;
	while (std::getline (mf, line)) {
		if (!line.empty () && line.back () == '\r') {
			line.pop_back ();
		}
		if (line.empty () || line.rfind ("#version", 0) == 0) {
			continue;
		}
		size_t const sp = line.find (' ');
		if (sp == std::string::npos) {
			continue;
		}
		_ranks[std::make_pair (line.substr (0, sp), line.substr (sp + 1))] = rank++;
	}

	auto special = [&] (char const* s, int64_t dflt) {
		auto i = _vocab.find (s);
		return i == _vocab.end () ? dflt : i->second;
	};
	_bos = special ("<s>", 0);
	_pad = special ("<pad>", 1);
	_eos = special ("</s>", 2);
	_unk = special ("<unk>", 3);

	if (_vocab.empty () || _ranks.empty ()) {
		error = "empty vocabulary or merges";
		_vocab.clear ();
		return false;
	}
	std::lock_guard<std::mutex> lm (_cache_lock);
	_cache.clear ();
	return true;
}

/* GPT-2's pattern:
 *   's|'t|'re|'ve|'m|'ll|'d| ?\p{L}+| ?\p{N}+| ?[^\s\p{L}\p{N}]+|\s+(?!\S)|\s+
 * on code points, alternatives tried in order at each position. */
std::vector<std::string>
BPETokenizer::pretokenize (std::string const& text)
{
	std::vector<gunichar> cp;
	std::vector<size_t>   off; /* byte offset of each code point, and the end */
	char const*           s = text.c_str ();
	char const*           e = s + text.size ();
	if (!g_utf8_validate (s, (gssize)text.size (), 0)) {
		/* not UTF-8: keep the bytes we can, as Latin-1 */
		std::string fixed;
		for (unsigned char c : text) {
			append_utf8 (fixed, c);
		}
		return pretokenize (fixed);
	}
	for (char const* q = s; q < e; q = g_utf8_next_char (q)) {
		cp.push_back (g_utf8_get_char (q));
		off.push_back (q - s);
	}
	off.push_back (text.size ());

	std::vector<std::string> out;
	size_t const             n = cp.size ();
	size_t                   i = 0;

	auto cls = [&] (size_t k) { return char_class (cp[k]); };

	while (i < n) {
		size_t end = i;
		/* contractions */
		if (cp[i] == '\'' && i + 1 < n) {
			static char const* const c2[] = { "s", "t", "m", "d" };
			static char const* const c3[] = { "re", "ve", "ll" };
			for (char const* c : c3) {
				if (i + 2 < n && cp[i + 1] == (gunichar)c[0] && cp[i + 2] == (gunichar)c[1]) {
					end = i + 3;
				}
			}
			if (end == i) {
				for (char const* c : c2) {
					if (cp[i + 1] == (gunichar)c[0]) {
						end = i + 2;
					}
				}
			}
		}
		if (end == i) {
			size_t k     = i;
			bool   space = cp[k] == ' ';
			if (space && k + 1 < n) {
				++k;
			}
			CharClass const c = cls (k);
			if ((k == i || space) && c != Space) {
				/* ` ?\p{L}+`, ` ?\p{N}+`, ` ?[^\s\p{L}\p{N}]+` */
				if (space && k == i) {
					/* a lone space at the end: falls to \s+ below */
				} else {
					size_t m = k;
					while (m < n && cls (m) == c) {
						++m;
					}
					end = m;
				}
			}
		}
		if (end == i && cls (i) == Space) {
			/* \s+(?!\S) then \s+ */
			size_t m = i;
			while (m < n && cls (m) == Space) {
				++m;
			}
			if (m < n && m - i > 1) {
				end = m - 1; /* leave the last space to prefix the next word */
			} else {
				end = m;
			}
		}
		if (end == i) {
			end = i + 1;
		}
		out.push_back (text.substr (off[i], off[end] - off[i]));
		i = end;
	}
	return out;
}

std::vector<std::string>
BPETokenizer::bpe (std::string const& word) const
{
	{
		std::lock_guard<std::mutex> lm (_cache_lock);
		auto                        i = _cache.find (word);
		if (i != _cache.end ()) {
			return i->second;
		}
	}
	/* split into code points (the mapped bytes) */
	std::vector<std::string> parts;
	for (char const* q = word.c_str (); *q; q = g_utf8_next_char (q)) {
		parts.push_back (std::string (q, g_utf8_next_char (q) - q));
	}
	while (parts.size () > 1) {
		int    best = INT_MAX;
		size_t at   = 0;
		for (size_t k = 0; k + 1 < parts.size (); ++k) {
			auto r = _ranks.find (std::make_pair (parts[k], parts[k + 1]));
			if (r != _ranks.end () && r->second < best) {
				best = r->second;
				at   = k;
			}
		}
		if (best == INT_MAX) {
			break;
		}
		/* merge every occurrence of that pair, left to right */
		std::string const a = parts[at];
		std::string const b = parts[at + 1];
		std::vector<std::string> merged;
		for (size_t k = 0; k < parts.size ();) {
			if (k + 1 < parts.size () && parts[k] == a && parts[k + 1] == b) {
				merged.push_back (a + b);
				k += 2;
			} else {
				merged.push_back (parts[k]);
				++k;
			}
		}
		parts.swap (merged);
	}
	std::lock_guard<std::mutex> lm (_cache_lock);
	if (_cache.size () > 20000) {
		_cache.clear ();
	}
	_cache[word] = parts;
	return parts;
}

std::vector<int64_t>
BPETokenizer::encode (std::string const& text, size_t max_len) const
{
	std::vector<int64_t> ids;
	ids.push_back (_bos);
	for (std::string const& piece : pretokenize (text)) {
		std::string mapped;
		for (unsigned char c : piece) {
			mapped += _byte_char[c];
		}
		for (std::string const& t : bpe (mapped)) {
			auto i = _vocab.find (t);
			ids.push_back (i == _vocab.end () ? _unk : i->second);
		}
	}
	if (max_len >= 2 && ids.size () > max_len - 1) {
		ids.resize (max_len - 1);
	}
	ids.push_back (_eos);
	return ids;
}
