import sys
import random

# Generate chunks of random length (1-100 bytes), each ending with a newline
num_chunks = 100
chunks = [(b'A' * random.randint(1, 100)) + b'\n' for _ in range(num_chunks)]

# HTTP request headers
sys.stdout.buffer.write(b'POST / HTTP/1.1\r\n')
sys.stdout.buffer.write(b'Host: localhost:8080\r\n')
sys.stdout.buffer.write(b'transfer-encoding: chunked\r\n')
sys.stdout.buffer.write(b'content-type: text/plain\r\n')
sys.stdout.buffer.write(b'\r\n')

# Chunked body
for chunk in chunks:
    sys.stdout.buffer.write(f'{len(chunk):X}\r\n'.encode())  # chunk size in hex
    sys.stdout.buffer.write(chunk + b'\r\n')

# Terminating chunk
sys.stdout.buffer.write(b'0\r\n\r\n')