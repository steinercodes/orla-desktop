#!/bin/sh
# In the place of orla-sound-filter: writes when it begins, what it is told, and when it ends.
echo begins >> "$ORLA_TOLD_FILTER"
while read -r line; do
    echo "$line" >> "$ORLA_TOLD_FILTER"
done
echo ends >> "$ORLA_TOLD_FILTER"
