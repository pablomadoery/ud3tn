#!/bin/bash
# SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
set -o errexit

TEST_MSG="μD3TN SQLite storage test"

SQL_SELECT="SELECT source, destination, creation_timestamp, sequence_number, fragment_offset, payload_length, hex(bundle) FROM bundles;"

# Run μD3TN instances
source $(dirname $0)/run_ud3tn.sh

# Configure a contact to the destination node via the SQLiteCLA
python $UD3TN_DIR/tools/aap/aap_config.py --schedule 0 2 100000 dtn://ud3tn2.dtn/ sqlite

# Send a bundle to the destination node
python $UD3TN_DIR/tools/aap2/aap2_send.py dtn://ud3tn2.dtn/bundlesink "$TEST_MSG"

# Wait a moment until μD3TN has stored the bundle in the database
sleep 1

# Query DB to verify the bundle is stored
sqlite3 "$TEST_DIR/test.sqlite" "$SQL_SELECT"
ROWS=$(sqlite3 "$TEST_DIR/test.sqlite" "SELECT COUNT(*) FROM bundles;")

if [ $ROWS != 1 ]; then
    echo "Bundle is not stored in the database"
    exit -1
fi

# Wait for the end of the contact
sleep 2

# Configure a contact to the destination node via the MTCPCLA
python $UD3TN_DIR/tools/aap/aap_config.py --schedule 2 10 100000 dtn://ud3tn2.dtn/ mtcp:localhost:4225

# Send a PUSH command to the SQLiteAgent to inject the bundles to μD3TN
python $UD3TN_DIR/tools/aap2/aap2_storage_agent.py \
    --storage-agent-eid "dtn://ud3tn1.dtn/sqlite" \
    push \
    --dest-eid-glob "dtn://ud3tn2.dtn*"

# Add a receiver to and verify the incomming bundle payload
python $UD3TN_DIR/tools/aap2/aap2_receive.py --socket "$UD3TN_DIR/ud3tn2.aap2.socket" --agentid bundlesink -c 1 --verify-pl "$TEST_MSG"

# Send a DELETE command to the SQLiteAgent to delete the bundle from the DB
python $UD3TN_DIR/tools/aap2/aap2_storage_agent.py \
    --storage-agent-eid "dtn://ud3tn1.dtn/sqlite" \
    delete \
    --dest-eid-glob "dtn://ud3tn2.dtn*"

# Wait a moment until μD3TN has deleted the bundle from the database
sleep 1

# Query DB to verify the bundle is deleted
sqlite3 "$TEST_DIR/test.sqlite" "$SQL_SELECT"

ROWS=$(sqlite3 "$TEST_DIR/test.sqlite" "SELECT COUNT(*) FROM bundles;")

if [ $ROWS != 0 ]; then
    echo "Bundle is not deleted from the database"
    exit -1
fi
