#!/bin/bash

# Student: David Tso
# Lab 11
# This script is used to initialize the PL with bitfile, configure the codec,
# and start the udp-streamer program using IP submitted by user.

echo "Content-type: text/html" # Tells the browser what kind of content to expect
echo "" # An empty line. Mandatory, if it is missed the page content will not load

# Read the submitted form data
read -r -n "$CONTENT_LENGTH" POST_DATA

# Extract destination IP
IP=$(echo "$POST_DATA" | sed -n 's/.*ip=\([^&]*\).*/\1/p')

# Validate IP address
if ! [[ "$IP" =~ ^([0-9]{1,3}\.){3}[0-9]{1,3}$ ]]; then
    echo "<p>Invalid IP address!</p>"
    echo "</body></html>"
    exit 1
fi

# Initialize the PL with bitfile
echo "<p><em>Loading PL...</em></p>"
fpgautil -b design_1_wrapper.bit.bin

# Configure the codec
echo "<p>Configuring Codec...</p>"
./configure_codec.sh

# Start UDP streamer in background
echo "<p>Starting UDP Streamer using IP: $IP</p>"
./stream_udp_data "$IP" &

echo "<p><em>All Done!</em></p>"
echo "</body></html>"
