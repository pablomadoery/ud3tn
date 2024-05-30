#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
# encoding: utf-8

import argparse
import sys

from google.protobuf.internal import encoder

from helpers import add_common_parser_arguments, initialize_logger

from ud3tn_utils.aap2 import (
    AAP2TCPClient,
    AAP2UnixClient,
    BundleADU,
    BundleADUFlags,
    ResponseStatus,
)
from ud3tn_utils.storage_agent import StorageCall, StorageOperation


def _init_parser():
    parser = argparse.ArgumentParser(
        description="send StorageAgent commands via uD3TN's AAP2 interface",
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


if __name__ == "__main__":

    parser = _init_parser()
    args = parser.parse_args()
    logger = initialize_logger(args.verbosity)

    cmd = StorageCall()
    if args.cmd == "delete":
        cmd.operation = StorageOperation.STORAGE_OPERATION_DELETE_BUNDLES
        cmd.metadata.eid_glob = args.filter
    elif args.cmd == "push":
        cmd.operation = StorageOperation.STORAGE_OPERATION_PUSH_BUNDLES
        cmd.metadata.eid_glob = args.filter
    else:
        logger.error(f"Invalid `cmd` argument: {args.cmd}")
        parser.print_help()
        sys.exit(1)

    cmd_bytes = cmd.SerializeToString()
    proto_msg = encoder._VarintBytes(len(cmd_bytes)) + cmd_bytes

    if args.tcp:
        aap2_client = AAP2TCPClient(address=args.tcp)
    else:
        aap2_client = AAP2UnixClient(address=args.socket)
    with aap2_client:
        secret = aap2_client.configure(
            args.agentid,
            subscribe=False,
            secret=args.secret,
        )

        logger.info("Assigned agent secret: '%s'", secret)

        aap2_client.send_adu(
            BundleADU(
                dst_eid=args.storage_agent_eid,
                payload_length=len(proto_msg),
                adu_flags=BundleADUFlags.BUNDLE_ADU_NORMAL,
            ),
            proto_msg,
        )

        assert (
            aap2_client.receive_response().response_status ==
            ResponseStatus.RESPONSE_STATUS_SUCCESS
        )
