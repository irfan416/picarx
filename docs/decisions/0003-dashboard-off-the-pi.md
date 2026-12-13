# 0003: Store and graph metrics off the Pi

**Context:** we want history and graphs, including what happened just before the
Pi lost power.

**Decision (proposed):** the Pi only exposes current values; Prometheus and
Grafana on the Windows PC collect, store and graph them.

**Alternatives:** a page served by the Pi (nothing to install, but no real
history); a cloud service (works away from home, needs accounts and care with data).

**Consequences:** software to install on Windows. No data is collected while the
PC is off.
