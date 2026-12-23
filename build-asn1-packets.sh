#!/usr/bin/env bash
set -e

cd lib/ttp2/src/helpers/asn1/
echo "Build asn1 packets..."
asn1Parser packets.asn1
