#!/bin/bash

# Student: David Tso
# Lab 11
# This script is used to grab required arguments from the webpage
# and use them to launch the milestone 1 demo script.

# Read submitted form data
read POST_DATA

# Extract IP address and number of packets
IP=$(echo "$POST_DATA" | sed -n 's/.*ip=\([^&]*\).*/\1/p')
NUM_PACKETS=$(echo "$POST_DATA" | sed -n 's/.*num_packets=\([^&]*\).*/\1/p')

# Run UDP sender
echo "Content-type: text/html"
echo ""

echo "<html><body>"
echo "<h2>Running Milestone 1 UDP Sender</h2>"

./udpsender "$IP" "$NUM_PACKETS"

echo "<p>UDP sender finished.</p>"
echo "</body></html>"