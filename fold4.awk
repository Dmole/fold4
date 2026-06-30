#!/usr/bin/awk -f

#
# fold.awk
#

BEGIN {
    # Check if max length argument is provided
    if (ARGC < 2) {
        print "Usage: ./fold.awk <max_length> [file...]" > "/dev/stderr"
        exit 1
    }
    
    # Assign the first argument to max
    max = ARGV[1] + 0
    
    # Remove it from ARGV so awk doesn't try to read a file named after the number
    delete ARGV[1]
    
    if (max <= 0) {
        print "Error: max length must be greater than 0" > "/dev/stderr"
        exit 1
    }
}

{
    buffer = $0

    # Process the buffer dynamically until it shrinks under the limit
    while (length(buffer) > max) {
        split_pt = 0

        # Tier 1: Look for end-of-phrase punctuation (".", "!", "?", ":")
        for (j = max; j > 0; j--) {
	    if (substr(buffer, j, 1) ~ /^[.!?:]$/) { split_pt = j; break }
        }

        # Tier 2: Look for mid-phrase punctuation (",", ";")
        if (split_pt == 0) {
            for (j = max; j > 0; j--) {
                if (substr(buffer, j, 1) ~ /^[,;]$/) { split_pt = j; break }
            }
        }

        # Tier 3: Look for space (" ", "\t")
        if (split_pt == 0) {
            for (j = max; j > 0; j--) {
                if (substr(buffer, j, 1) ~ /^[ \t]$/) { split_pt = j; break }
            }
        }

        # Tier 4: Look for any non-alphanumeric character
        if (split_pt == 0) {
            for (j = max; j > 0; j--) {
                if (substr(buffer, j, 1) ~ /[^a-zA-Z0-9]/) { split_pt = j; break }
            }
        }

        # Fallback hard cut
        if (split_pt == 0) {
            split_pt = max
        }

        # Extract and print the current chunk
        print substr(buffer, 1, split_pt)

        # Shrink the buffer to the remaining text and trim leading spaces
        buffer = substr(buffer, split_pt + 1)
        sub(/^[ \t]+/, "", buffer)
    }
    # Print whatever remains in the buffer for this line
    print buffer
}
