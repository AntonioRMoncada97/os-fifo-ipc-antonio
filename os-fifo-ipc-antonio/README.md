# OS IPC with FIFOs (C, Linux)

Three small projects that evolve from a basic FIFO echo server into a miniature IPC subsystem with typed messages and a semaphore‑guarded critical section.

## Structure
```
os-fifo-ipc-antonio/
├── part1-echo/          # Basic FIFO echo server/client
├── part2-mq/            # Adds message-queue style ops (open/send/receive)
├── part3-semaphore/     # Semaphore (P/V) + wait queue; critical section demo
├── docs/                # Assignment brief (if provided)
├── scripts/             # Utility scripts
├── Makefile             # Build all parts
└── .gitignore
```

## Build (Linux)
You need GCC and POSIX APIs (mkfifo, open, read, write).
```bash
# Build everything
make

# Or build a part
cd part1-echo && make
cd part2-mq && make
cd part3-semaphore && make
```

## Run (examples)
**Part 1 – Echo**
```bash
# Terminal 1
cd part1-echo && ./server

# Terminal 2 (Client 1)
cd part1-echo && ./client
# enter: 1
# choose option 1, type a message, see echo

# Terminal 3 (Client 2)
cd part1-echo && ./client
# enter: 2
```

**Part 2 – Message Queue**
```bash
# Terminal 1
cd part2-mq && ./server

# Terminal 2
cd part2-mq && ./client
# 5) Open/Create Msg Queue -> note MQ_ID from server
# 1) Send Message -> enter MQ_ID, a message type (e.g., 42), and message text

# Terminal 3
cd part2-mq && ./client
# 4) Receive Message -> enter same MQ_ID and the type you want to receive
```

**Part 3 – Semaphore (Critical Section)**
```bash
# Terminal 1
cd part3-semaphore && ./server

# Terminal 2 (Client 1)
cd part3-semaphore && ./client
# 6) Critical Section Demo

# Terminal 3 (Client 2)
cd part3-semaphore && ./client
# 6) Critical Section Demo (will wait until Client 1 signals)
```

## Cleanup
If a run crashes or gets interrupted, FIFOs may remain in `/tmp`. Use:
```bash
./scripts/clean_fifos.sh
```
or manually remove:
```bash
rm -f /tmp/serverFifo /tmp/Client*Fifo
```

## Notes
- All demos use named FIFOs in `/tmp`. Run on Linux.
- If a client starts before the server, opening the server FIFO for writing will fail – start the server first.
- These examples are simplified for class demos (single global MQ id, simple semaphore with a wait queue), not production IPC.

## Credits
Code authored by Antonio Moncada for Operating Systems coursework. This repository organizes the work for portfolio presentation.
