import camera
for fmt in (camera.RGB565, camera.JPEG):
    try:
        print("REVIEW_CAMERA_VGA", fmt, camera.init(pixformat=fmt, framesize=camera.VGA))
        frame = camera.snapshot()
        print("REVIEW_CAMERA_FRAME", None if frame is None else (frame.width(), frame.height()))
    except Exception as e:
        print("REVIEW_CAMERA_ERROR", repr(e))
print("PROBE_DONE")
