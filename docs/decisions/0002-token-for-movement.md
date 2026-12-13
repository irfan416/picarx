# 0002: Token to move, no token to stop

**Context:** anyone on the network could drive the car.

**Decision:** moving needs `PICARX_API_TOKEN`; without it the server refuses to
move. `/stop` needs no token.

**Alternatives:** user accounts (too much for one user); no login (unsafe).

**Consequences:** someone on the network can stop the car. The token is sent
unencrypted until the connection uses TLS.
