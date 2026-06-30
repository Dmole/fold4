#!/bin/bash

T="this is long, and has some extra stuff, and some other stuff.\n\nAnd_then_there_was_a_non-alphanumeric_wrap"
echo -e "$T" | /bin/time -v ./fold4.awk 22
echo -e "$T" | /bin/time -v ./rust/target/fold4 22
