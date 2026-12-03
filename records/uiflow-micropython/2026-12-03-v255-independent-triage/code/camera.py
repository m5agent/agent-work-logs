import camera
print("REVIEW_CAMERA_RGB", camera.init(pixformat=camera.RGB565, framesize=camera.QQVGA))
i = camera.snapshot()
print("REVIEW_FRAME", i.width(), i.height())
print("PROBE_DONE")
