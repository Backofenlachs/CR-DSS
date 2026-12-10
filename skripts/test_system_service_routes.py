import urllib.request
import json

base_url = "http://127.0.0.1:8081"

for endpoint in ["/health", "/system", "/status"]:
    try:
        with urllib.request.urlopen(base_url + endpoint, timeout=5) as response:
            json.load(response)
            print(f"[OK] {endpoint} ({response.status})")
    except Exception as error:
        print(f"[FAIL] {endpoint}: {error}")