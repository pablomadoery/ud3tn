#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# encoding: utf-8

"""Minimal Bundle Dispatcher service with static routing for uD3TN-NG."""

import argparse
import json

from ud3tn_utils.aap2 import (
    AAP2UnixClient,
    AAP2TCPClient,
    AAPResponse,
    AuthType,
    DispatchReason,
    DispatchResult,
    ResponseStatus,
)
from helpers import add_common_parser_arguments, initialize_logger

# Which DispatchReason values we accept for bundles to be forwarded
# (in other cases they are dropped).
VALID_DISPATCH_REASONS = (
    DispatchReason.DISPATCH_REASON_NO_FIB_ENTRY,
)


# TODO: Move to `pyd3tn` and check if it is equivalent to `eid.c:get_node_id()`
def get_node_eid(eid):
    if eid[0:6] == "dtn://":
        return "dtn://" + eid.split("/")[2] + "/"
    elif eid[0:4] == "ipn:":
        return eid.split(".")[0] + ".0"
    else:
        raise ValueError("Cannot determine the node prefix for the given EID.")


def run_static_bdm(aap2_client, routing_dict):
    logger.info("Waiting for dispatch requests...")

    while True:
        msg = aap2_client.receive_msg()
        if not msg:
            return

        if msg.WhichOneof("msg") != "dispatch_request":
            logger.info("Received message with field '%s' set, discarding.",
                        msg.WhichOneof("msg"))
            aap2_client.send_response_status(
                ResponseStatus.RESPONSE_STATUS_SUCCESS,
            )
            continue

        if msg.dispatch_request.reason not in VALID_DISPATCH_REASONS:
            logger.info("Received dispatch request with reason %d, dropping.",
                        msg.dispatch_request.reason)
            aap2_client.send_response_status(
                ResponseStatus.RESPONSE_STATUS_SUCCESS,
            )
            continue

        # Main dispatch logic
        bdl = msg.dispatch_request.bundle
        dst_node_id = get_node_eid(bdl.dst_eid)
        next_hop_node_id = routing_dict.get(
            dst_node_id,
            # default: assume identity (destination must be next hop)
            dst_node_id,
        )
        logger.info("Determined next hop '%s' for bundle with dst = '%s'.",
                    next_hop_node_id, bdl.dst_eid)
        disp_result = DispatchResult(
            next_hops=[DispatchResult.NextHopEntry(node_id=next_hop_node_id)]
        )
        aap2_client.send(AAPResponse(
            response_status=ResponseStatus.RESPONSE_STATUS_SUCCESS,
            dispatch_result=disp_result,
        ))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="bundle dispatcher module using a static table",
    )
    add_common_parser_arguments(parser)
    parser.add_argument(
        "routing_table_file",
        help="the JSON file to determine the next hop for a given bundle",
    )

    args = parser.parse_args()
    logger = initialize_logger(args.verbosity)

    with open(args.routing_table_file) as f:
        routing_dict = json.load(f)

    if args.tcp:
        aap2_client = AAP2TCPClient(address=args.tcp)
    else:
        aap2_client = AAP2UnixClient(address=args.socket)
    with aap2_client:
        secret = aap2_client.configure(
            args.agentid,
            subscribe=True,
            secret=args.secret,
            auth_type=AuthType.AUTH_TYPE_BUNDLE_DISPATCH,
        )
        logger.info("AAP 2.0 agent registered and configured as BDM!")
        logger.info("Assigned agent secret: '%s'", secret)
        run_static_bdm(aap2_client, routing_dict)
