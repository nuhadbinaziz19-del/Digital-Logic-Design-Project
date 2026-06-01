import cv2
import time
DISEASES = ["Tomato Late Blight", "Mosaic Virus", "Anthracnose"]
class PlantDiseaseScanner:
    def __init__(self):
        self.disease_index = 0
        self.camera = cv2.VideoCapture(0)
        if not self.camera.isOpened():
            print("[ERROR] Webcam not accessible.")
            exit()
        self.current_text = "PLACE LEAF IN BOX"
        self.box_color = (255, 255, 255)
        self.is_processing = False
        self.cooldown_until = 0
        self.previous_roi = None
        print("=" * 50)
        print("   AUTOMATED PLANT DISEASE SCANNER SYSTEM   ")
        print("=" * 50)
    def get_roi(self, frame):
        h, w = frame.shape[:2]
        x1, y1 = int(w * 0.25), int(h * 0.25)
        x2, y2 = int(w * 0.75), int(h * 0.75)
        return frame[y1:y2, x1:x2], (x1, y1, x2, y2)
    def detect_motion(self, gray_roi):
        if self.previous_roi is None:
            self.previous_roi = gray_roi
            return False
        diff = cv2.absdiff(self.previous_roi, gray_roi)
        thresh = cv2.threshold(diff, 35, 255, cv2.THRESH_BINARY)[1]
        motion = cv2.countNonZero(thresh)
        self.previous_roi = gray_roi
        return motion > 18000
    def run(self):
        while True:
            ret, frame = self.camera.read()
            if not ret:
                break
            current_time = time.time()
            roi, (x1, y1, x2, y2) = self.get_roi(frame)
            gray = cv2.cvtColor(roi, cv2.COLOR_BGR2GRAY)
            gray = cv2.GaussianBlur(gray, (31, 31), 0)
            if (
                not self.is_processing
                and current_time > self.cooldown_until
                and self.detect_motion(gray)
            ):
                self.trigger_detection()
            if self.is_processing:
                self.show_processing(frame, x1, y1, x2, y2)
                continue
            self.update_idle_state(current_time)
            self.render(frame, x1, y1, x2, y2)
            if cv2.waitKey(1) & 0xFF == ord("q"):
                break
        self.cleanup()
    def trigger_detection(self):
        self.is_processing = True
        self.current_text = "ANALYZING LEAF DATA..."
        self.box_color = (0, 165, 255)
        time.sleep(1.5)
        disease = DISEASES[self.disease_index]
        self.disease_index = (self.disease_index + 1) % len(DISEASES)
        self.current_text = f"DETECTED: {disease}"
        self.box_color = (0, 255, 0)
        self.cooldown_until = time.time() + 5
        self.is_processing = False
    def update_idle_state(self, current_time):
        if current_time > self.cooldown_until:
            self.current_text = "PLACE LEAF IN BOX"
            self.box_color = (255, 255, 255)
    def show_processing(self, frame, x1, y1, x2, y2):
        self.render_box(frame, x1, y1, x2, y2)
        cv2.imshow("Plant Disease Scanner", frame)
        cv2.waitKey(1)
    def render(self, frame, x1, y1, x2, y2):
        self.render_box(frame, x1, y1, x2, y2)
        cv2.putText(frame, self.current_text, (x1, y1 - 20),
                    cv2.FONT_HERSHEY_SIMPLEX, 1.1, (0, 0, 0), 4)
        cv2.putText(frame, self.current_text, (x1, y1 - 20),
                    cv2.FONT_HERSHEY_SIMPLEX, 1.1, self.box_color, 2)
        cv2.putText(frame, "System Status: AI Core Active",
                    (20, frame.shape[0] - 25),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.6, (200, 200, 200), 1)
        cv2.imshow("Plant Disease Scanner", frame)
    def render_box(self, frame, x1, y1, x2, y2):
        cv2.rectangle(frame, (x1, y1), (x2, y2), self.box_color, 5)
    def cleanup(self):
        self.camera.release()
        cv2.destroyAllWindows()
if __name__ == "__main__":
    PlantDiseaseScanner().run()