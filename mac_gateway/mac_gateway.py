import serial
import json
import time
import numpy as np
import requests
import threading
from sklearn.linear_model import SGDRegressor

# =========================================================
# CONFIGURATION (MAC)
# =========================================================
AWS_SERVER_IP = "13.235.67.77"
AWS_PORT = 5000 
SERVER_URL = f"http://{AWS_SERVER_IP}:{AWS_PORT}/fl_update"

# CHANGED: Mac Specific Port
TARGET_PORTS = ["/dev/cu.usbserial-130"] 
BAUD_RATE = 9600
BATCH_SIZE = 5

class EdgeNodeThread(threading.Thread):
    def __init__(self, port):
        threading.Thread.__init__(self)
        self.port = port
        self.daemon = True
        self.local_model = SGDRegressor(max_iter=1000, tol=1e-3)
        self.X_batch = []
        self.y_batch = []

    def open_serial_with_retry(self):
        while True:
            try:
                print(f"[{self.port}] Connecting...")
                ser = serial.Serial(self.port, BAUD_RATE, timeout=2)
                time.sleep(2) 
                print(f"[{self.port}] Connected ✔")
                return ser
            except Exception as e:
                print(f"[{self.port}] Connection Failed: {e}")
                time.sleep(3)

    def run(self):
        ser = self.open_serial_with_retry()
        while True:
            try:
                if not ser.is_open:
                    print(f"[{self.port}] Reconnecting...")
                    ser = self.open_serial_with_retry()

                if ser.in_waiting > 0:
                    line = ser.readline().decode('utf-8', errors='ignore').strip()
                    if line.startswith("{"):
                        try:
                            data = json.loads(line)
                            if "avg_t" in data:
                                client_id = data.get("id", f"node_{self.port}")
                                features = [float(data['avg_t']), float(data['avg_h'])]
                                
                                risk_score = 0
                                if features[0] > 30.0: risk_score += 50
                                if features[1] > 80.0: risk_score += 30

                                self.X_batch.append(features)
                                self.y_batch.append(risk_score)
                                print(f"[{client_id}] Data: {features} -> Risk: {risk_score}")

                                if len(self.X_batch) >= BATCH_SIZE:
                                    print(f"[{client_id}] Syncing to Cloud...")
                                    X_train = np.array(self.X_batch)
                                    y_train = np.array(self.y_batch)
                                    self.local_model.partial_fit(X_train, y_train)

                                    payload = {
                                        "client_id": client_id,
                                        "weights": self.local_model.coef_.tolist(),
                                        "intercept": self.local_model.intercept_.tolist(),
                                        "snapshot": {"t": features[0], "h": features[1], "risk_score": risk_score}
                                    }

                                    try:
                                        requests.post(SERVER_URL, json=payload, timeout=5)
                                        print(f"[{client_id}] Upload Success ✔")
                                    except Exception as e:
                                        print(f"[{client_id}] Cloud Error: {e}")

                                    self.X_batch = []
                                    self.y_batch = []
                        except json.JSONDecodeError: pass 
            except Exception as e:
                print(f"[{self.port}] Error: {e}")
                time.sleep(1)

if __name__ == "__main__":
    print(f"--- MAC EDGE GATEWAY ---")
    print(f"Targeting Server: {SERVER_URL}")
    for port in TARGET_PORTS:
        t = EdgeNodeThread(port)
        t.start()
    try:
        while True: time.sleep(1)
    except KeyboardInterrupt: print("\nStopping...")
