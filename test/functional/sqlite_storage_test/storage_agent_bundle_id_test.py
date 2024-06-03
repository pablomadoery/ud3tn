#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
# encoding: utf-8

import logging
import os
import shutil
import subprocess
import sqlite3 
import sys
import threading
from time import sleep

from google.protobuf.internal import encoder

from ud3tn_utils.aap import AAPUnixClient
from ud3tn_utils.aap2 import (
    AAP2TCPClient,
    AAP2UnixClient,
    BundleADU,
    BundleADUFlags,
    ResponseStatus,
)
from ud3tn_utils.config import ConfigMessage, make_contact
from ud3tn_utils.storage_agent import StorageCall, StorageOperation

# 1:1 copied from tools/aap2/aap2_receive.py
def run_aap_recv(aap2_client, max_count, output, verify_pl, newline):
    logger.info("Waiting for bundles...")
    counter = 0

    while True:
        msg = aap2_client.receive_msg()
        if not msg:
            return

        msg_type = msg.WhichOneof("msg")
        if msg_type == "keepalive":
            logger.debug("Received keepalive message, acknowledging.")
            aap2_client.send_response_status(
                ResponseStatus.RESPONSE_STATUS_ACK
            )
            continue
        elif msg_type != "adu":
            logger.info("Received message with field '%s' set, discarding.",
                        msg_type)
            continue

        adu_msg, bundle_data = aap2_client.receive_adu(msg.adu)
        aap2_client.send_response_status(
            ResponseStatus.RESPONSE_STATUS_SUCCESS
        )

        enc = False
        err = False

        if (adu_msg.adu_flags & BundleADUFlags.BUNDLE_ADU_BPDU) != 0:
            payload = cbor.loads(bundle_data)
            bundle = Bundle.parse(payload[2])
            payload = bundle.payload_block.data
            enc = True
        else:
            payload = bundle_data

        if not err:
            enc = " encapsulated" if enc else ""
            logger.info(
                "Received%s bundle from '%s', payload len = %d",
                enc,
                msg.adu.src_eid,
                len(payload),
            )
            output.write(payload)
            if newline:
                output.write(b"\n")
            output.flush()
            if verify_pl is not None and verify_pl.encode("utf-8") != payload:
                logger.fatal("Unexpected payload != '%s'", verify_pl)
                sys.exit(1)
        else:
            logger.warning(
                "Received administrative record of unknown type from '%s'!",
                msg.adu.src_eid
            )

        counter += 1
        if max_count and counter >= max_count:
            logger.info("Expected amount of bundles received, terminating.")
            return

def aap2_recv(verify_pl):
    with AAP2UnixClient(address="ud3tn2.aap2.socket") as aap2_client:
        secret = aap2_client.configure(
            "bundlesink",
            subscribe=True,
            secret=None,
            keepalive_seconds=0,
        )
        run_aap_recv(
            aap2_client,
            1,
            sys.stdout.buffer,
            verify_pl,
            True,
        )

def configure_sqlite_contact(aap2_client, duration):
    config_msg = bytes(ConfigMessage(
        "dtn://ud3tn2.dtn",
        "sqlite",
        contacts=[
            make_contact(0, duration, 100000)
        ],
    ))

    aap2_client.send_adu(
        BundleADU(
            dst_eid="dtn://ud3tn1.dtn/config",
            payload_length=len(config_msg),
            adu_flags=BundleADUFlags.BUNDLE_ADU_NORMAL,
        ),
        config_msg,
    )

    assert (
        aap2_client.receive_response().response_status ==
        ResponseStatus.RESPONSE_STATUS_SUCCESS
    )

def configure_mtcp_contact(aap2_client, duration):
    config_msg = bytes(ConfigMessage(
        "dtn://ud3tn2.dtn",
        "mtcp:localhost:4225",
        contacts=[
            make_contact(0, duration, 100000)
        ],
    ))

    aap2_client.send_adu(
        BundleADU(
            dst_eid="dtn://ud3tn1.dtn/config",
            payload_length=len(config_msg),
            adu_flags=BundleADUFlags.BUNDLE_ADU_NORMAL,
        ),
        config_msg,
    )

    assert (
        aap2_client.receive_response().response_status ==
        ResponseStatus.RESPONSE_STATUS_SUCCESS
    )

def aap2_send_msg(aap2_client, msg):
    payload_bytes = msg.encode("utf-8")
    
    aap2_client.send_adu(
        BundleADU(
            dst_eid="dtn://ud3tn2.dtn/bundlesink",
            payload_length=len(payload_bytes),
            adu_flags=BundleADUFlags.BUNDLE_ADU_NORMAL,
        ),
        payload_bytes,
    )

    return aap2_client.receive_response()

def aap2_send_storage_cmd(aap2_client, storage_operation, bundle_headers):
    cmd = StorageCall()
    cmd.operation = storage_operation
    #cmd.metadata.eid_glob = "dtn://ud3tn*"
    cmd.id.source_eid = bundle_headers.src_eid
    cmd.id.destination_eid = bundle_headers.dst_eid
    cmd.id.creation_timestamp = bundle_headers.creation_timestamp_ms
    cmd.id.sequence_number = bundle_headers.sequence_number
    cmd.id.fragment_offset = 0
    cmd.id.payload_length = bundle_headers.payload_length    
    cmd_bytes = cmd.SerializeToString()
    proto_msg = encoder._VarintBytes(len(cmd_bytes)) + cmd_bytes

    aap2_client.send_adu(
        BundleADU(
            dst_eid="dtn://ud3tn1.dtn/sqlite",
            payload_length=len(proto_msg),
            adu_flags=BundleADUFlags.BUNDLE_ADU_NORMAL,
        ),
        proto_msg,
    )

    assert (
        aap2_client.receive_response().response_status ==
        ResponseStatus.RESPONSE_STATUS_SUCCESS
    )

if __name__ == "__main__":

    logger = logging.getLogger(__name__)
    logger.setLevel(logging.DEBUG)
    
    test_dir = os.environ["TEST_DIR"]
    test_msg = "uD3TN SQLite storage test"

    # Run receiver thread
    recv_thread = threading.Thread(target=aap2_recv, args=(test_msg,))
    recv_thread.start()

    with AAP2UnixClient(address="ud3tn.aap2.socket") as aap2_client:
        with sqlite3.connect(f"{test_dir}/test.sqlite") as db:
            secret = aap2_client.configure(
                None,
                subscribe=False,
                secret=None,
            )

            configure_sqlite_contact(aap2_client, 2)
            bundle_headers = aap2_send_msg(aap2_client, test_msg).bundle_headers
            aap2_send_msg(aap2_client, "Saved, but neither sent nor deleted")
                        
            # Waiting for the end of the sqlite contact
            sleep(3)

            # Verify the bundle is stored in the database
            rows = db.execute("SELECT * FROM bundles;").fetchall()
            assert len(rows) == 2

            configure_mtcp_contact(aap2_client, 2)

            aap2_send_storage_cmd(
                aap2_client,
                StorageOperation.STORAGE_OPERATION_PUSH_BUNDLES,
                bundle_headers
            )

            #sleep(1)

            aap2_send_storage_cmd(
                aap2_client,
                StorageOperation.STORAGE_OPERATION_DELETE_BUNDLES,
                bundle_headers
            )

            # Wait a second until μD3TN has completed the database transaction 
            sleep(2)
            # Verify the bundle is deleted from the database
            rows = db.execute("SELECT * FROM bundles;").fetchall()            
            assert len(rows) == 1

    recv_thread.join(timeout=1)
    if recv_thread.is_alive():
        sys.exit(1)
