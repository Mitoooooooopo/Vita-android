
import sys

count = int(sys.argv[1]) if len(sys.argv) > 1 else 128

if count <= 0:
    raise SystemExit("Wrapper count must be positive")

print("// Generated wrapper declarations")

for i in range(count):
    print(f"MAKE_WRAPPER({i})")

print(f"\nWrapperFn wrappers[{count}] = {{")

for i in range(count):
    end = "," if i < count - 1 else ""
    print(f"    wrapper_{i}{end}")

print("};")
