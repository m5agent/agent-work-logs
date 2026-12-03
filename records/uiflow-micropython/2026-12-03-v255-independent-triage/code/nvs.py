import esp32
s=esp32.NVS("review")
for val in (-2147483648, 2147483647):
    try:
        s.set_i32("edge", val)
        print("REVIEW_NVS", val, s.get_i32("edge"))
    except Exception as e:
        print("REVIEW_NVS", val, repr(e))
print("PROBE_DONE")
