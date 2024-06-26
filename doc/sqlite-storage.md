# SQLite Storage

The SQLite-based persistent storage back-end is implemented in μD3TN as an ordinary CLA. Bundles sent via this CLA are written to a SQLite database instead of being transferred to another node. By default, a volatile in-memory database with shared cache is used (`sqlite:file::memory:?cache=shared`). As several database connections are open, the "cache=shared" option is mandatory. To save bundles beyond the lifetime of the μD3TN, a dedicated database file must be specified (e.g. `sqlite:~/ud3tn.dtn`). Bundles can also be fed back into the μD3TN. From the point of view of the μD3TN, returning bundles is no different from receiving bundles via a CLA.

To interact with the SQLite storage, for example to delete bundles or send them to μD3TN, special commands can be sent to a local application agent that is connected to the SQLiteCLA. The protocol spoken by SQLiteAgent is based on Protobuf and allows to apply an operation to a set of packages selected by the destination EID.
Note that only local bundles with the AAP 2.0 flag `BUNDLE_ADU_WITH_BDM_AUTH` will be accepted for security reasons.

## How to interact with the storage

1. Run μD3TN with enabled MTCP and SQLite CLA

    ```sh
    ./build/posix/ud3tn --cla "sqlite:ud3tn.sqlite;mtcp:*,4224"
    ```

2. Run a second μD3TN instance as receiver

    ```sh
    ./build/posix/ud3tn --eid dtn://a.dtn/ --aap-socket ud3tn-a.socket --cla "mtcp:*,4225"
    ```

3. Connect a receiver to the second μD3TN instance

    ```sh
    python tools/aap/aap_receive.py --socket ud3tn-a.socket --agentid bundlesink
    ```

4. Configure a contact to the destination node via the SQLiteCLA

    ```sh
    python tools/aap/aap_config.py --schedule 1 10 100000 dtn://a.dtn/ sqlite
    ```

5. Send a bundle to `dtn://a.dtn`

    ```sh
    python tools/aap/aap_send.py dtn://a.dtn/bundlesink "Hello"
    ```

6. Query the database to verify the bundle is stored

    ```sh
    sqlite3 ud3tn.sqlite "SELECT source, destination, creation_timestamp, hex(bundle) FROM bundles;"
    ```

7. Configure a contact

    ```sh
    python tools/aap/aap_config.py --schedule 1 60 100000 dtn://a.dtn/ mtcp:localhost:4225
    ```
8. Send a command to the SQLiteAgent to inject the stored bundle back to μD3TN

    ```sh
    python tools/aap/aap_storage_agent.py push --dest-eid-glob "dtn://a.dtn*"
    ```

9. Verify the bundle is received by `aap_receive`

10. Send a command to the SQLiteAgent to delete the stored bundle

    ```sh
    python tools/aap/aap_storage_agent.py delete --dest-eid-glob "dtn://a.dtn*"
    ```

11. Query the database to verify the bundle is deleted

    ```sh
    sqlite3 ud3tn.sqlite "SELECT source, destination, creation_timestamp, hex(bundle) FROM bundles;"
    ```
