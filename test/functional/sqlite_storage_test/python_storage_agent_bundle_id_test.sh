#!/bin/bash
# SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
set -o errexit

# Run μD3TN instances
source $(dirname $0)/run_ud3tn.sh

python $(dirname $0)/storage_agent_bundle_id_test.py
