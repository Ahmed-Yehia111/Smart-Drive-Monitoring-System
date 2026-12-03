"""Read eye state from the camera and optionally send its number to a PIC."""

import argparse
from pathlib import Path
import time

import cv2
import mediapipe as mp
import numpy as np
from mediapipe.tasks.python import BaseOptions
from mediapipe.tasks.python.vision import FaceLandmarker, FaceLandmarkerOptions, RunningMode


MODEL = Path(__file__).with_name("face_landmarker.task")
CLOSED_EYE_EAR = 0.20

STATES = {
    0: "OPEN",
    1: "CLOSED",
    2: "NO PERSON",
}
LEFT_EYE = (362, 385, 387, 263, 373, 380)
RIGHT_EYE = (33, 160, 158, 133, 153, 144)


def eye_aspect_ratio(points: list[tuple[int, int]]) -> float:
    """Return EAR for six eye points in order around the eye."""
    vertical_a = ((points[1][0] - points[5][0]) ** 2 + (points[1][1] - points[5][1]) ** 2) ** 0.5
    vertical_b = ((points[2][0] - points[4][0]) ** 2 + (points[2][1] - points[4][1]) ** 2) ** 0.5
    horizontal = ((points[0][0] - points[3][0]) ** 2 + (points[0][1] - points[3][1]) ** 2) ** 0.5
    return (vertical_a + vertical_b) / (2 * horizontal) if horizontal else 0.0


def get_eye_points(landmarks, indices, width: int, height: int) -> list[tuple[int, int]]:
    return [
        (int(landmarks[index].x * width), int(landmarks[index].y * height))
        for index in indices
    ]


def get_state(ear: float | None) -> int:
    if ear is None:
        return 2
    if ear <= CLOSED_EYE_EAR:
        return 1
    return 0


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--camera", type=int, default=0, help="Camera number (default: 0)")
    parser.add_argument("--port", help="Optional PIC serial port, e.g. COM3 or /dev/ttyUSB0")
    args = parser.parse_args()

    if not MODEL.is_file():
        raise FileNotFoundError(f"Face model file is missing: {MODEL}")

    connection = None
    if args.port:
        try:
            import serial
        except ImportError as exc:
            raise RuntimeError("Install the packages listed in requirements.txt first") from exc
        connection = serial.Serial(args.port, 9600, timeout=0)

    camera = cv2.VideoCapture(args.camera)
    if not camera.isOpened():
        camera.release()
        if connection:
            connection.close()
        raise RuntimeError(f"Could not open camera {args.camera}")

    landmarker = FaceLandmarker.create_from_options(
        FaceLandmarkerOptions(
            base_options=BaseOptions(model_asset_path=str(MODEL)),
            running_mode=RunningMode.VIDEO,
            num_faces=1,
        )
    )
    last_sent_state = None
    last_timestamp = 0

    print("Press Q in the camera window to quit.")
    if connection is None:
        print("PIC not connected; showing output in this terminal only.")

    try:
        while True:
            success, frame = camera.read()
            if not success:
                raise RuntimeError("Could not read a frame from the camera")

            height, width = frame.shape[:2]
            rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
            image = mp.Image(image_format=mp.ImageFormat.SRGB, data=rgb)
            timestamp = max(time.monotonic_ns() // 1_000_000, last_timestamp + 1)
            last_timestamp = timestamp
            result = landmarker.detect_for_video(image, timestamp)

            ear = None
            if result.face_landmarks:
                face = result.face_landmarks[0]
                left_points = get_eye_points(face, LEFT_EYE, width, height)
                right_points = get_eye_points(face, RIGHT_EYE, width, height)
                ear = (eye_aspect_ratio(left_points) + eye_aspect_ratio(right_points)) / 2
                cv2.polylines(frame, [np.array(left_points)], True, (0, 255, 0), 1)
                cv2.polylines(frame, [np.array(right_points)], True, (0, 255, 0), 1)

            state = get_state(ear)
            if connection and state != last_sent_state:
                try:
                    connection.write(str(state).encode("ascii"))
                except OSError as exc:
                    print(f"\nUART disconnected: {exc}")
                    connection.close()
                    connection = None
                last_sent_state = state

            print(f"\rOUTPUT={state}  EYES={STATES[state]}", end="", flush=True)
            cv2.putText(
                frame,
                f"OUTPUT {state}: EYES {STATES[state]}",
                (15, 35),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.8,
                (0, 255, 0),
                2,
            )
            cv2.imshow("Eye state - press Q to quit", frame)
            if cv2.waitKey(1) & 0xFF == ord("q"):
                break
    finally:
        print()
        camera.release()
        landmarker.close()
        cv2.destroyAllWindows()
        if connection:
            connection.close()


if __name__ == "__main__":
    try:
        main()
    except (FileNotFoundError, RuntimeError, OSError) as error:
        raise SystemExit(str(error)) from error
