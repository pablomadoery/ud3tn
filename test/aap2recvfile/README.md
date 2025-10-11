# aap2recvfile

This is a simple C utility to receive a single bundle ADU into a file via AAP2, which also serves as an example for using the µD3TN AAP2 C API.

It is mainly intended as a utility for testing and as an example how to use the C API.
The code intentionally does not implement all features such as displaying received bundle flags or registering for already-used agent IDs with a secret.

For usage instructions, execute `aap2recvfile -h`.
