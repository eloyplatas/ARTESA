//! Artesa: what Previo itself makes of a signal, for artesa_previo_test.sh.
//! Only the preamp and the oversampling: input (stdin) and output are stereo float32,
//! the output with four channels, wet and dry.
use hybrideq_engine::preamp_only::{effective_factor, Mode, PreampEngine, Settings};
use std::io::{Read, Write};

#[path = "@PREVIO@/src/multirate.rs"]
mod multirate;
use multirate::Multirate;

const BLOCK: usize = 64;

fn main() {
    let a: Vec<String> = std::env::args().collect();
    let sr: f64 = a[1].parse().unwrap();
    let kind: usize = a[2].parse().unwrap();
    let mode = [Mode::Standard, Mode::Circuit, Mode::Hq][a[3].parse::<usize>().unwrap()];
    let factor = effective_factor(a[4].parse().unwrap(), mode);
    let linear = a[5] == "1";
    let gains: [f32; 2] = [a[6].parse().unwrap(), a[7].parse().unwrap()];

    let mut raw = Vec::new();
    std::io::stdin().read_to_end(&mut raw).unwrap();
    let x: Vec<f32> = raw.chunks_exact(4).map(|b| f32::from_le_bytes([b[0], b[1], b[2], b[3]])).collect();
    let n = x.len() / 2;

    let at = |i: usize| Settings { kind, mode, pad: 1, gain_db: if i < n / 2 { gains[0] } else { gains[1] }, factor };
    let mut e = PreampEngine::default();
    e.prepare(sr, BLOCK, &at(0));
    e.reset();
    let mut wet = Multirate::new(sr, BLOCK);
    let mut dry = Multirate::new(sr, BLOCK);
    wet.set(factor, linear);
    dry.set(factor, linear);
    eprintln!("{}", wet.latency_for(factor, linear));

    let mut out = Vec::with_capacity(n * 16);
    let mut i = 0;
    while i < n {
        let m = BLOCK.min(n - i);
        let ch = |c: usize| (0..m).map(|k| x[2 * (i + k) + c]).collect::<Vec<f32>>();
        let (mut wl, mut wr, mut dl, mut dr) = (ch(0), ch(1), ch(0), ch(1));
        e.set(&at(i));
        wet.process(&mut [&mut wl, &mut wr], m, |c| e.process(c));
        dry.process(&mut [&mut dl, &mut dr], m, |_| {});
        for k in 0..m {
            for v in [wl[k], wr[k], dl[k], dr[k]] {
                out.extend_from_slice(&v.to_le_bytes());
            }
        }
        i += m;
    }
    std::io::stdout().write_all(&out).unwrap();
}
