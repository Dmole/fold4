#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>

// Helper to determine the byte length of a UTF-8 character
size_t utf8_char_len(unsigned char c) {
    if ((c & 0x80) == 0) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1; // Fallback for invalid UTF-8
}

// Process a single line according to the hierarchical wrapping logic
void process_line(char *buffer, size_t max) {
    // Rust's .lines() strips trailing newlines; we must do this manually for getline
    size_t len = strlen(buffer);
    while (len > 0 && (buffer[len - 1] == '\n' || buffer[len - 1] == '\r')) {
        buffer[len - 1] = '\0';
        len--;
    }

    char *current = buffer;

    while (1) {
        size_t char_count = 0;
        size_t byte_end = 0;
        size_t current_len = strlen(current);

        // Find the exact byte index that matches our character limit
        while (byte_end < current_len) {
            if (char_count == max) break;
            byte_end += utf8_char_len((unsigned char)current[byte_end]);
            char_count++;
        }

        // If remaining characters are within max, print what's left and break
        if (char_count <= max && byte_end == current_len) {
            if (*current != '\0') {
                printf("%s\n", current);
            }
            break;
        }

        // Tier 4: Fallback hard cut (guaranteed to be on a UTF-8 boundary)
        size_t split_pt = byte_end;
        int found = 0;

        // Search backward from byte_end - 1
        // Tier 1: .!?:
        for (ssize_t i = byte_end - 1; i >= 0; i--) {
            if (strchr(".!?:", current[i])) { split_pt = i + 1; found = 1; break; }
        }
        
        // Tier 2: ,;
        if (!found) {
            for (ssize_t i = byte_end - 1; i >= 0; i--) {
                if (strchr(",;", current[i])) { split_pt = i + 1; found = 1; break; }
            }
        }
        
        // Tier 3: space, tab
        if (!found) {
            for (ssize_t i = byte_end - 1; i >= 0; i--) {
                if (current[i] == ' ' || current[i] == '\t') { split_pt = i + 1; found = 1; break; }
            }
        }
        
        // Tier 4 check: non-alphanumeric. 
        // We restrict this to ASCII to avoid splitting inside multibyte UTF-8 characters.
        if (!found) {
            for (ssize_t i = byte_end - 1; i >= 0; i--) {
                unsigned char c = current[i];
                if (c < 128 && !isalnum(c)) { 
                    split_pt = i + 1; 
                    found = 1; 
                    break; 
                }
            }
        }

        // Extract and print the current chunk by temporarily null-terminating it
        char temp = current[split_pt];
        current[split_pt] = '\0';
        printf("%s\n", current);
        current[split_pt] = temp; // Restore the character

        // Advance the pointer (shrink the buffer)
        current += split_pt;

        // Trim leading spaces/tabs for the next iteration
        while (*current == ' ' || *current == '\t') {
            current++;
        }
    }
}

void process_stream(FILE *stream, size_t max) {
    char *line = NULL;
    size_t len = 0;
    
    // getline handles dynamic allocation, preventing buffer overflows on long lines
    while (getline(&line, &len, stream) != -1) {
        process_line(line, max);
    }

    free(line);
}

int main(int argc, char *argv[]) {
    // Check if max length argument is provided
    if (argc < 2) {
        const char *prog_name = (argc > 0) ? argv[0] : "fold";
        fprintf(stderr, "Usage: %s <max_length> [file...]\n", prog_name);
        return 1;
    }

    // Parse the first argument as our max length limit
    char *endptr;
    long max_long = strtol(argv[1], &endptr, 10);
    
    if (max_long <= 0 || *endptr != '\0') {
        fprintf(stderr, "Error: max length must be an integer greater than 0\n");
        return 1;
    }
    
    size_t max = (size_t)max_long;

    // If file paths are provided, process them; otherwise process stdin
    if (argc > 2) {
        for (int i = 2; i < argc; i++) {
            FILE *file = fopen(argv[i], "r");
            if (!file) {
                fprintf(stderr, "Error opening file '%s'\n", argv[i]);
                continue;
            }
            process_stream(file, max);
            fclose(file);
        }
    } else {
        process_stream(stdin, max);
    }

    return 0;
}
