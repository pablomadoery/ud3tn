# SQLite Storage

The SQLite-based persistent storage back-end is implemented in μD3TN as an ordinary CLA. Bundles sent via this CLA are written to a SQLite database instead of being transferred to another node. By default, a volatile in-memory database with shared cache is used (`sqlite:file::memory:?cache=shared`). As several database connections are open, the "cache=shared" option is mandatory. To save bundles beyond the lifetime of the μD3TN, a dedicated database file must be specified (e.g. `sqlite:~/ud3tn.dtn`). Bundles can also be fed back into the μD3TN. From the point of view of the μD3TN, returning bundles is no different from receiving bundles via a CLA.

To interact with the SQLite storage, for example to delete bundles or send them to μD3TN, special commands can be sent to a local application agent that is connected to the SQLiteCLA. The protocol spoken by SQLiteAgent is based on Protobuf and allows to apply an operation to a set of packages selected by the destination EID.
Note that only local bundles with the AAP 2.0 flag `BUNDLE_ADU_WITH_BDM_AUTH` will be accepted for security reasons.

In real scenarios, the storage is accessed via a BDM. The BDM decides when bundles should be sent to the storage and when they should be retrieved. Nevertheless, for simple tests, you want to interact with the storage without a BDM. This requires a workaround in which a "virtual" contact to the storage is configured. This process is described in the following section.

## How to interact with the storage

1. Run μD3TN with enabled MTCP and SQLite CLA

    ```sh
    ./build/posix/ud3tn --cla "sqlite:ud3tn.sqlite;mtcp:*,4224"
    ```

2. Run a second μD3TN instance as receiver

    ```sh
    ./build/posix/ud3tn --eid dtn://ud3tn2.dtn/ --aap2-socket ud3tn2.aap2.socket --cla "mtcp:*,4225"
    ```

3. Connect a receiver to the second μD3TN instance

    ```sh
    aap2-receive --socket ud3tn2.aap2.socket --agentid bundlesink
    ```

4. Configure a "virtual" contact to the destination node via the SQLiteCLA

    ```sh
    aap2-config --schedule 1 10 100000 dtn://ud3tn2.dtn/ sqlite
    ```

5. Send a bundle to `dtn://ud3tn2.dtn`

    ```sh
    aap2-send dtn://ud3tn2.dtn/bundlesink "Hello"
    ```

6. Query the database to verify the bundle is stored

    ```sh
    sqlite3 ud3tn.sqlite "SELECT source, destination, creation_timestamp, hex(bundle) FROM bundles;"
    ```

7. Configure a contact

    ```sh
    aap2-config --schedule 1 60 100000 dtn://ud3tn2.dtn/ mtcp:localhost:4225
    ```
8. Send a command to the SQLiteAgent to inject the stored bundle back to μD3TN

    ```sh
    aap2-storage-agent push --dest-eid-glob "dtn://ud3tn2.dtn*"
    ```

9. Verify the bundle is received by `aap2-receive`

10. Send a command to the SQLiteAgent to delete the stored bundle

    ```sh
    aap2-storage-agent delete --dest-eid-glob "dtn://ud3tn2.dtn*"
    ```

11. Query the database to verify the bundle is deleted

    ```sh
    sqlite3 ud3tn.sqlite "SELECT source, destination, creation_timestamp, hex(bundle) FROM bundles;"
    ```
