use scirs2_sparse::CsrMatrix;
use std::{hint::black_box, time::Instant};
fn main() {
    for (n, k) in [
        (1000, 1),
        (1000, 4),
        (1000, 16),
        (2000, 32),
        (2000, 64),
        (5000, 24),
    ] {
        let mut r = Vec::new();
        let mut c = Vec::new();
        let mut v = Vec::new();
        for i in 0..n {
            for j in 0..k {
                r.push(i);
                c.push((i * 43 + j * 17) % n);
                v.push(((i * 97 + j * 7) % 251) as f64 / 123. - 1.);
            }
        }
        let a = CsrMatrix::new(v, r, c, (n, n)).unwrap();
        let x: Vec<_> = (0..n)
            .map(|i| ((i * 31) % 577) as f64 / 287. - 1.)
            .collect();
        let scores = a.dot(&x).unwrap();
        for x in scores {
            print!("{:016x}", x.to_bits());
        }
        println!();
        let mut times = vec![];
        for _ in 0..51 {
            let start = Instant::now();
            black_box(a.dot(black_box(&x)).unwrap());
            times.push(start.elapsed().as_nanos());
        }
        times.sort();
        eprintln!("{n} {k} {}", times[25]);
    }
}
