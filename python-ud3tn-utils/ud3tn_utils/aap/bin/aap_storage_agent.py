#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
# encoding: utf-8

import argparse
import logging
import sys

from google.protobuf.internal import encoder


from ud3tn_utils.aap import AAPUnixClient, AAPTCPClient
from ud3tn_utils.storage_agent import StorageCall, StorageOperation
from ud3tn_utils.aap.bin.helpers import (
    add_common_parser_arguments,
    initialize_logger,
)


logger = logging.getLogger(__name__)


def _init_parser():
    parser = argparse.ArgumentParser(
        description="send StorageAgent commands via uD3TN's AAP interface",
    )

    add_common_parser_arguments(parser)

    parser.add_argument(
        "--storage-agent-eid",
        type=str,
        default="dtn://ud3tn.dtn/sqlite",
        help="destination EID (dtn or ipn URI) of the StorageAgent",
    )

    subparser = parser.add_subparsers(dest="cmd")

    delete_parser = subparser.add_parser("delete")
    delete_parser.add_argument(
        "filter",
        type=str,
        help="delete bundles that match the specified destination EID glob"
    )

    push_parser = subparser.add_parser("push")
    push_parser.add_argument(
        "filter",
        type=str,
        help="push bundles that match the specified destination EID glob"
    )

    return parser


def main():
    parser = _init_parser()
    args = parser.parse_args()
    global logger
    logger = initialize_logger(args.verbosity)

    cmd = StorageCall()
    if args.cmd == "delete":
        cmd.operation = StorageOperation.STORAGE_OPERATION_DELETE_BUNDLES
        cmd.filter.eid_glob = args.filter
    elif args.cmd == "push":
        cmd.operation = StorageOperation.STORAGE_OPERATION_PUSH_BUNDLES
        cmd.filter.eid_glob = args.filter
    else:
        logger.error(f"Invalid `cmd` argument: {args.cmd}")
        parser.print_help()
        sys.exit(1)

    cmd_bytes = cmd.SerializeToString()
    proto_msg = encoder._VarintBytes(len(cmd_bytes)) + cmd_bytes

    if args.tcp:
        aap_client = AAPTCPClient(address=args.tcp)
    else:
        aap_client = AAPUnixClient(address=args.socket)
    with aap_client:
        aap_client.register()
        aap_client.send_bundle(args.storage_agent_eid, proto_msg)


if __name__ == "__main__":
    main()
