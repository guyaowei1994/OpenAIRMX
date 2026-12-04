"""Run only on the lab hotspot, with the OpenAIRMX firmware on its ESP32."""
import argparse
import hashlib
import hmac
import json
import socket
from urllib.parse import urlencode
from urllib.request import ProxyHandler, build_opener

IP = '192.168.4.1'
KEY = 'synthetic-lab-key'
MAC = '123456789abc'


def field(text):
    data = text.encode()
    return len(data).to_bytes(2, 'big') + data


def packet(kind, body=b''):
    size = len(body)
    length = bytearray()
    while size >= 128:
        length.append((size % 128) | 128)
        size //= 128
    length.append(size)
    return bytes([kind]) + length + body


def read_packet(stream):
    first = stream.read(1)
    if not first:
        raise EOFError('MQTT disconnected')
    length = 0
    for base in (1, 128):
        byte = stream.read(1)
        if not byte:
            raise EOFError('Incomplete MQTT packet')
        length += (byte[0] & 127) * base
        if byte[0] < 128:
            payload = stream.read(length)
            if len(payload) != length:
                raise EOFError('Incomplete MQTT payload')
            return first[0], payload
    raise ValueError('MQTT packet too large')


def run(drop_ack):
    query = urlencode({'path': 'aw/GET/genId',
                       'params': json.dumps({'type': 20, 'key': KEY, 'mac': MAC})})
    no_proxy = build_opener(ProxyHandler({}))
    with no_proxy.open(f'http://{IP}/aw?{query}', timeout=5) as response:
        dev_id = json.load(response)['data']['awId']
    tx = f'airwater/01/0/1/1/{dev_id}'
    rx = f'airwater/01/1/0/1/{dev_id}'
    state = dict(power=0, mode=1, cadr=42, lock=0, uv=1, anion=1, h0=5042)
    with socket.create_connection((IP, 1883), timeout=5) as conn:
        conn.settimeout(20)
        with conn.makefile('rb') as stream:
            conn.sendall(packet(0x10, field('MQTT') + b'\x04\x02\x00\x3c' + field('lab-a3s')))
            if read_packet(stream) != (0x20, b'\x00\x00'):
                raise ValueError('CONNECT failed')
            conn.sendall(packet(0x82, b'\x00\x01' + field(rx) + b'\x00'))
            if read_packet(stream) != (0x90, b'\x00\x01\x00'):
                raise ValueError('SUBSCRIBE failed')
            report = lambda: packet(0x30, field(tx) + json.dumps({'cmdId': 1001, 'data': state}).encode())
            conn.sendall(report())
            print(f'模拟 A3S 已上线（ID {dev_id}），20 秒内从网页操作开关。', flush=True)
            header, payload = read_packet(stream)
            topic = field(rx)
            if header != 0x30 or not payload.startswith(topic):
                raise ValueError('Wrong command topic')
            command = payload[len(topic):]
            envelope, sig = command[1:-1].rsplit(b',"sig":', maxsplit=1)
            expected = hashlib.md5(envelope + b',' + KEY.encode()).hexdigest()
            if not hmac.compare_digest(json.loads(sig), expected):
                raise ValueError('Wrong command signature')
            obj = json.loads(command)
            if obj['cmdId'] != 1000:
                raise ValueError('Wrong command type')
            if any(obj['data'].get(key) != state[key] for key in ('mode','cadr','lock','uv','anion')):
                raise ValueError('Power command changed another field')
            state['power'] = obj['data']['power']
            print(f'收到签名正确的电源命令，目标状态 {state["power"]}。', flush=True)
            if not drop_ack:
                conn.sendall(report())
            # Keep the connection open so the board can report confirmation or timeout.
            import time
            time.sleep(10)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--drop-ack', action='store_true')
    run(parser.parse_args().drop_ack)
