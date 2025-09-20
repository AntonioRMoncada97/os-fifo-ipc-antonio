#!/usr/bin/env bash
set -eu
echo "Cleaning FIFOs in /tmp..."
rm -f /tmp/serverFifo /tmp/Client*Fifo || true
echo "Done."
