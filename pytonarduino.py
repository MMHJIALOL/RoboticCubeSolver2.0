import serial
import time

PORT    = "COM8"
BAUD    = 115200
TIMEOUT = 1.0

# Read moves from output.txt
try:
    with open(r"C:\Users\ishaa\Desktop\PY\kociemba\output.txt", "r") as f:
        MOVES = f.read().strip()
except FileNotFoundError:
    print("ERROR: output.txt not found!")
    exit()

def main():
    print(f"Opening {PORT}@{BAUD}")
    try:
        # Open the serial port
        ser = serial.Serial(PORT, BAUD, timeout=TIMEOUT)
        
        # --- THE FIX ---
        print("Initializing Arduino (waiting for reboot)...", end="", flush=True)
        time.sleep(2)           # Give Arduino time to restart after connection
        ser.reset_input_buffer() # Clear any electrical noise/junk from the buffer
        print(" Done.")
        # ---------------

        # Wait for Arduino to send "READY"
        print("Waiting for READY...", end="", flush=True)
        start_wait = time.time()
        while True:
            # Use 'readline' and handle decoding
            line = ser.readline().decode(errors='ignore').strip()
            
            if line:
                print(f"\n< Received: {line}")
            
            if "READY" in line:
                print("Arduino is synchronized!")
                break
            
            if time.time() - start_wait > 15:
                print("\nERROR: Timeout waiting for READY. Check your COM port and Arduino Power.")
                ser.close()
                return
            print(".", end="", flush=True)

        # Send moves
        cmd = MOVES + "\n"
        print(f"Sending Moves: {MOVES}")
        ser.write(cmd.encode())

        t0 = None
        # Listen for START and TIME messages from Arduino
        while True:
            line = ser.readline().decode(errors='ignore').strip()
            if not line:
                continue
            print("<", line)
            
            if "START" in line:
                t0 = time.time()
                print(">> Solving started...")
            elif line.startswith("TIME:"):
                t1 = time.time()
                try:
                    reported = float(line.split()[1])
                    actual = t1 - t0 if t0 else 0
                    print(f"\nResult:")
                    print(f">> Arduino reports {reported:.3f}s")
                    print(f">> PC measured {actual:.3f}s")
                except (IndexError, ValueError):
                    print(">> Could not parse time from Arduino.")
                break

        ser.close()
        print("Connection closed.")

    except serial.SerialException as e:
        print(f"\nERROR: Could not open {PORT}. Is the Arduino IDE Serial Monitor open?")
        print(f"Details: {e}")

if __name__ == "__main__":
    main()