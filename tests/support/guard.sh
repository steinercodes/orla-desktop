#!/usr/bin/env bash
# Ends the programs of a test when the test itself is killed, which leaves it no time to do that. It reads the number of
# each group of programs, one in each line, and then "done" when the test ended them.
groups=()
while read -r line; do
    [[ $line == done ]] && exit
    groups+=("$line")
done
for signal in TERM KILL; do
    for group in "${groups[@]}"; do
        kill -s "$signal" -- "-$group" 2> /dev/null
    done
    sleep 5
done
