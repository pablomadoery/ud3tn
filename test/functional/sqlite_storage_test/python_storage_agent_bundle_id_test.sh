#!/bin/bash
# SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
set -o errexit

# Run μD3TN instances
source $(dirname $0)/run_ud3tn.sh

python tools/aap2/aap2_bdm_ud3tn_routing.py -vv & DISPATCHER_PID=$!
sleep 1 # give the dispatcher some time to start

timeout -v 30 python $(dirname $0)/storage_agent_bundle_id_test.py

kill -TERM $DISPATCHER_PID
