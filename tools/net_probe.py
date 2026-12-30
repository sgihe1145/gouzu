#!/usr/bin/env python3
"""Two endpoints, real UDP on loopback only, deterministic virtual-time link.

This is a protocol experiment for Gouzu, not a game client or an Internet test.
Run: python3 tools/net_probe.py > tests/network/loopback.csv
"""
import csv
import heapq
import math
import random
import socket
import struct
import sys
from contextlib import ExitStack

# Simulated milliseconds, independent random loss in each direction.
# A 30 Hz input is 16 bytes. Each snapshot is padded to a budgeted 768 bytes.
HEADER = struct.Struct("!BIII")  # message, session generation, sent ms, counter
FRAME = struct.Struct("!IIbbHI")  # sequence, time, stick x/y, button mask, reserved
INPUT, STATE, RESUME = 1, 2, 3
LENGTH = 30_000
OUTAGE = (10_000, 11_500)
TTL = 200
SEEDS = 12
CASES = [
    # name, nominal RTT, one-way jitter radius, loss, changed port after outage
    ("clean", 30, 0, 0, False),
    ("mobile", 90, 28, .03, False),
    ("poor", 160, 65, .10, False),
    ("burst", 90, 28, .03, False),
    ("handover", 90, 28, .03, True),
]


def percentile(series, p):
    return sorted(series)[math.ceil(len(series) * p / 100) - 1]


def run(stack, seed, history, rtt, jitter, loss, handover, burst):
    def endpoint():
        sock = stack.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
        sock.bind(("127.0.0.1", 0))
        sock.settimeout(1.0)
        return sock

    host, client = endpoint(), endpoint()
    old_client = client
    peer = client
    generation = host_generation = 1
    rng = random.Random(seed)
    queue = []
    order = 0

    def online(t):
        return not handover or not (OUTAGE[0] <= t < OUTAGE[1])

    def emit(now, source, dest, data):
        nonlocal order
        arrival = now + rtt // 2 + rng.randint(-jitter, jitter)
        # Four short bidirectional blackouts. Inputs are still produced while
        # the link is down, unlike a detected disconnect with a new session.
        blackout = burst and any(start <= now < start+250 for start in (3000,10000,17000,24000))
        if rng.random() >= loss and not blackout and online(now) and online(arrival):
            order += 1
            heapq.heappush(queue, (arrival, order, source, dest, data))

    pressed = set()
    processed = set()
    durations, state_times = [], []
    stale = duplicate = recovered = 0
    last_state = -1
    synced = True
    frames = []
    # Sample at 30 Hz; one discrete action (e.g. dodge) every 6 samples.
    samples = {round(i * 1000 / 30): i for i in range(LENGTH * 30 // 1000)}
    for now in range(LENGTH + 500):
        if handover and now == OUTAGE[1]:
            client = endpoint()
            assert client.getsockname() != old_client.getsockname()
            generation += 1
            synced = False
            frames.clear()  # never replay movement/skills from the old session
        if now in samples and online(now) and synced:
            seq = samples[now]
            fire = seq % 6 == 3
            if fire:
                pressed.add(seq)
            frames.append(FRAME.pack(seq, now, 65, -34, int(fire), 0))
            frames = frames[-history:]
            emit(now, client, host, HEADER.pack(INPUT, generation, now, len(frames))
                 + b"".join(frames))
        if not synced and (now - OUTAGE[1]) % 100 == 0:
            emit(now, client, host, HEADER.pack(RESUME, generation, now, 0))
        if now % 50 == 0:
            state = HEADER.pack(STATE, host_generation, now, len(processed))
            emit(now, host, peer, state.ljust(768, b"\0"))

        while queue and queue[0][0] <= now:
            arrival, _, source, dest, body = heapq.heappop(queue)
            # Real socket I/O only after the virtual link delivers a datagram.
            source.sendto(body, dest.getsockname())
            data, sender = dest.recvfrom(1200)
            assert data == body and sender == source.getsockname()
            kind, epoch, sent, count = HEADER.unpack_from(data)
            if dest is host:
                if kind == RESUME and epoch == host_generation + 1:
                    # Simulates acceptance of an already authorised reconnect.
                    # Production needs session authentication, absent by design here.
                    host_generation = epoch
                    peer = source
                    # Explicit late input from the previous port and generation.
                    old = HEADER.pack(INPUT, 1, now, 1) + FRAME.pack(9999, now, 0, 0, 1, 0)
                    order += 1
                    heapq.heappush(queue, (now+5, order, old_client, host, old))
                    continue
                if epoch != host_generation or source is not peer:
                    stale += 1
                    continue
                if kind != INPUT:
                    continue
                assert len(data) == HEADER.size + count * FRAME.size
                for seq, start, _, _, buttons, _ in FRAME.iter_unpack(data[HEADER.size:]):
                    if not buttons or now-start > TTL:
                        continue
                    if seq in processed:
                        duplicate += 1
                        continue
                    assert seq in pressed
                    processed.add(seq)
                    durations.append(now-start)
            elif dest is client and kind == STATE and epoch == generation and sent > last_state:
                assert len(data) == 768
                last_state = sent
                state_times.append(now)
                if not synced:
                    synced = True
                    recovered = now-OUTAGE[1]
    assert synced and (not handover or (stale >= 1 and recovered > 0))
    assert len(durations) == len(processed)
    if loss == 0:
        assert pressed == processed
    return (len(pressed), durations, max(b-a for a,b in zip(state_times, state_times[1:])),
            duplicate, stale, recovered)


def main():
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(("case", "seeds", "input_frames_per_packet", "issued", "applied",
                  "miss_pct", "accepted_input_p95_ms", "worst_snapshot_gap_ms",
                  "deduplicated", "rejected_old", "resume_p95_ms"))
    for name, *params in CASES:
        for copies in (1, 3):
            samples = []
            for seed in range(SEEDS):
                with ExitStack() as stack:
                    samples.append(run(stack, seed, copies, *params, name=="burst"))
            count, durations, gaps, duplicates, stale, recovery = zip(*samples)
            total = sum(count)
            times = [t for run_times in durations for t in run_times]
            out.writerow((name, SEEDS, copies, total, len(times),
                          f"{(1-len(times)/total)*100:.3f}", percentile(times,95),
                          max(gaps), sum(duplicates), sum(stale), percentile(recovery,95)))


if __name__ == "__main__":
    main()
