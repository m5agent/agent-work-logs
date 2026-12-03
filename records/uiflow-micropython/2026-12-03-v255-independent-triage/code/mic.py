import M5
M5.begin()
b = bytearray(1600)
print("REVIEW_MIC_BEGIN", M5.Mic.begin())
print("REVIEW_MIC_RECORD", M5.Mic.record(b, 8000, False))
v = M5.Mic.isRecording()
print("REVIEW_MIC_ACTIVE", v, type(v))
M5.Mic.end()
print("PROBE_DONE")
