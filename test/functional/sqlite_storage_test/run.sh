#!/bin/bash
# SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0

set -o errexit

# This assumes you are running the command from within the "ud3tn" directory.
UD3TN_DIR="$(pwd)"
TEST_DIR="/tmp/ud3tn-sqlite-test"
TEST_MSG="μD3TN SQLite storage test"

SQL_SELECT="SELECT source, destination, creation_timestamp, sequence_number, fragment_offset, payload_length, hex(bundle) FROM bundles;"

exit_handler() {
    cd "$UD3TN_DIR"

    kill -TERM $UD3TN1_PID
    kill -TERM $UD3TN2_PID
    echo "Waiting for uD3TN to exit gracefully - if it doesn't, check for sanitizer warnings."
    wait $UD3TN1_PID || true
    wait $UD3TN2_PID || true

    sleep 1
    echo ">>> UD3TN1 LOGFILE"
    cat "$TEST_DIR/ud3tn1.log" || true
    echo
    echo ">>> UD3TN2 LOGFILE"
    cat "$TEST_DIR/ud3tn2.log" || true

    echo
}

rm -rf $TEST_DIR

mkdir -p $TEST_DIR

# Start first uD3TN instance (u3dtn1)
"$UD3TN_DIR/build/posix/ud3tn" -L 4 -e "dtn://ud3tn1.dtn/" -c "sqlite:$TEST_DIR/test.sqlite;mtcp:127.0.0.1,4224" > "$TEST_DIR/ud3tn1.log" 2>&1 &
UD3TN1_PID=$!
sleep 1

# Start second uD3TN instance (ud3tn2)
"$UD3TN_DIR/build/posix/ud3tn" -e "dtn://ud3tn2.dtn/" -c "mtcp:127.0.0.1,4225" -s "$UD3TN_DIR/ud3tn2.aap.socket" -S "$UD3TN_DIR/ud3tn2.aap2.socket" > "$TEST_DIR/ud3tn2.log" 2>&1 &
UD3TN2_PID=$!
sleep 1

trap exit_handler EXIT

# Configure a contact to the destination node via the SQLiteCLA
python $UD3TN_DIR/tools/aap/aap_config.py --schedule 1 2 100000 dtn://ud3tn2.dtn/ sqlite

# Send a bundle to the destination node
python $UD3TN_DIR/tools/aap2/aap2_send.py dtn://ud3tn2.dtn/bundlesink "$TEST_MSG"

# Wait a moment until μD3TN has stored the bundle in the database
sleep 3

# Query DB to verify the bundle is stored
sqlite3 "$TEST_DIR/test.sqlite" "$SQL_SELECT"
ROWS=$(sqlite3 "$TEST_DIR/test.sqlite" "SELECT COUNT(*) FROM bundles;")

if [ $ROWS != 1 ]; then
    echo "Bundle is not stored in the database"
    exit -1
fi

# Configure a contact to the destination node via the MTCPCLA
python $UD3TN_DIR/tools/aap/aap_config.py --schedule 2 10 100000 dtn://ud3tn2.dtn/ mtcp:localhost:4225

# Wait a second until μD3TN has configured the contact
sleep 1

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
sleep 3

# Query DB to verify the bundle is deleted
sqlite3 "$TEST_DIR/test.sqlite" "$SQL_SELECT"

ROWS=$(sqlite3 "$TEST_DIR/test.sqlite" "SELECT COUNT(*) FROM bundles;")

if [ $ROWS != 0 ]; then
    echo "Bundle is not deleted from the database"
    exit -1
fi
