#ifndef PARTYBOARD_BOWSER_BRIDGE_H
#define PARTYBOARD_BOWSER_BRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

// Starts the localhost TCP bridge (127.0.0.1:28765) for Bowser GamePad v3 Companion.
void BowserBridgeStart(void);

// Stops the localhost TCP bridge thread cleanly on shutdown.
void BowserBridgeStop(void);

// Registers the active board's BoardSpace table pointer and count for 64-bit PC telemetry.
void BowserBridgeSetSpaceTable(const void *spaces, int count, int stride);

#ifdef __cplusplus
}
#endif

#endif
