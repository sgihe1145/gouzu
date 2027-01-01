#pragma once
// Set once before distributing builds. Only a public HTTPS origin, never a secret.
#define GOUZU_ROOMS_DEFAULT "https://gouzu-raid.gouzu-room-worker.workers.dev"
// Both Workers forward to the same room service.
#define GOUZU_ROOMS_GATE "https://gouzu-gate.gouzu-room-worker.workers.dev"
