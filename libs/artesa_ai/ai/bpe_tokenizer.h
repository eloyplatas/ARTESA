/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "ai/visibility.h"

namespace ArtesaAI {

/** Byte-level BPE (GPT-2 / RoBERTa), as Hugging Face's RobertaTokenizer:
 * GPT-2's pre-tokenisation pattern, bytes mapped to printable characters,
 * merges by rank, then <s> ... </s>. Reads the standard vocab.json and
 * merges.txt. Used by the CLAP text encoder (sample search). */
class LIBARTESA_AI_API BPETokenizer
{
public:
	BPETokenizer ();

	bool load (std::string const& vocab_json, std::string const& merges_txt, std::string& error);
	bool loaded () const { return !_vocab.empty (); }

	/** Token ids with <s> and </s>, at most max_len in all (truncated). */
	std::vector<int64_t> encode (std::string const& text, size_t max_len = 77) const;

	/** The pieces (pre-tokenised words) of a text, for tests. */
	static std::vector<std::string> pretokenize (std::string const& text);

	int64_t bos () const { return _bos; }
	int64_t eos () const { return _eos; }
	int64_t pad () const { return _pad; }
	int64_t unk () const { return _unk; }

private:
	std::vector<std::string> bpe (std::string const& word) const;

	std::unordered_map<std::string, int64_t> _vocab;
	std::map<std::pair<std::string, std::string>, int> _ranks;
	std::string _byte_char[256]; ///< byte -> its UTF-8 printable stand-in
	int64_t     _bos, _eos, _pad, _unk;

	mutable std::mutex _cache_lock;
	mutable std::unordered_map<std::string, std::vector<std::string> > _cache;
};

} // namespace ArtesaAI
