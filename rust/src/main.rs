use std::env;
use std::fs::File;
use std::io::{self, BufRead, BufReader};
use std::process;

fn main() {
    let args: Vec<String> = env::args().collect();

    // Check if max length argument is provided
    if args.len() < 2 {
        let prog_name = args.get(0).map(|s| s.as_str()).unwrap_or("fold");
        eprintln!("Usage: {} <max_length> [file...]", prog_name);
        process::exit(1);
    }

    // Parse the first argument as our max length limit
    let max: usize = match args[1].parse() {
        Ok(n) if n > 0 => n,
        _ => {
            eprintln!("Error: max length must be an integer greater than 0");
            process::exit(1)
        }
    };

    // If file paths are provided, process them; otherwise process stdin
    if args.len() > 2 {
        for filename in &args[2..] {
            match File::open(filename) {
                Ok(file) => {
                    let reader = BufReader::new(file);
                    process_lines(reader, max);
                }
                Err(e) => eprintln!("Error opening file '{}': {}", filename, e),
            }
        }
    } else {
        let stdin = io::stdin();
        let reader = stdin.lock();
        process_lines(reader, max);
    }
}

fn process_lines<R: BufRead>(reader: R, max: usize) {
    for line_result in reader.lines() {
        let mut buffer = match line_result {
            Ok(line) => line,
            Err(e) => {
                eprintln!("Error reading line: {}", e);
                continue;
            }
        };

        // Process the buffer dynamically until it shrinks under the limit
        while buffer.chars().count() > max {
            // Find the exact byte index that matches our character limit
            let mut byte_end = buffer.len();
            for (i, (byte_idx, _)) in buffer.char_indices().enumerate() {
                if i == max {
                    byte_end = byte_idx;
                    break;
                }
            }

            let search_window = &buffer[..byte_end];
            let split_pt;

            if let Some(pos) = search_window.rfind(|c| ".!?:".contains(c)) {
                split_pt = pos + 1;
            } else if let Some(pos) = search_window.rfind(|c| ",;".contains(c)) {
                split_pt = pos + 1;
            } else if let Some(pos) = search_window.rfind(|c| " \t".contains(c)) {
                split_pt = pos + 1;
            } else if let Some(pos) = search_window.rfind(|c: char| !c.is_alphanumeric()) {
                split_pt = pos + 1;
            } else {
                // Tier 4: Fallback hard cut
                split_pt = byte_end;
            }

            // Extract and print the current chunk
            println!("{}", &buffer[..split_pt]);

            // Shrink the buffer to the remaining text and trim leading spaces/tabs
            buffer = buffer[split_pt..]
                .trim_start_matches(|c| c == ' ' || c == '\t')
                .to_string();
        }

        // Print whatever remains in the buffer for this line
        println!("{}", buffer);
    }
}
