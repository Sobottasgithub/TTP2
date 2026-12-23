#!/usr/bin/env bash
set -e

cd lib/ttp2/src/helpers/asn1/
echo "Build asn1 packets..."

{
    echo "Packets DEFINITIONS EXPLICIT TAGS ::= BEGIN"
    cat common.asn1
    cat tdfs.asn1
    cat root_packets.asn1
    echo "END"
} > packets.asn1

asn1Parser packets.asn1

rm packets.asn1
