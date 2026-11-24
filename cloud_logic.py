"""Pure timing logic, independent of camera/model packages."""
import json


DEFAULT_THRESHOLD = 0.25
DEFAULT_HOLD_SECONDS = 1.5
WEATHER_MODES = ('sunny', 'cloudy', 'rainy')
DEFAULT_MAPPING = {
    'Anger': 'rainy',
    'Contempt': 'cloudy',
    'Disgust': 'rainy',
    'Fear': 'rainy',
    'Happiness': 'sunny',
    'Neutral': 'cloudy',
    'Sadness': 'rainy',
    'Surprise': 'sunny',
}


def load_mapping(path):
    """Overlay the selected cues onto the built-in mapping."""
    mapping = json.loads(path.read_text(encoding='utf-8-sig'))
    if not isinstance(mapping, dict):
        raise ValueError('Expected a JSON object of expression labels and weather values')
    for label, weather in mapping.items():
        if label not in DEFAULT_MAPPING or weather not in WEATHER_MODES:
            raise ValueError(f'Invalid expression/weather pair: {label!r} -> {weather!r}')
    return DEFAULT_MAPPING | mapping

class StableWeather:
    def __init__(self, hold=DEFAULT_HOLD_SECONDS):
        self.hold=hold
        self.current='cloudy'
        self.candidate=None
        self.since=0.
    def observe(self, mode, now):
        if mode!=self.candidate:
            self.candidate=mode
            self.since=now
        if now-self.since>=self.hold:
            self.current=mode
        return self.current

def choose_mode(face_count, emotion, confidence, threshold=DEFAULT_THRESHOLD,
                *, smile_threshold=DEFAULT_THRESHOLD, mapping=DEFAULT_MAPPING):
    required_confidence = smile_threshold if emotion == 'Happiness' else threshold
    if not face_count or confidence < required_confidence:
        return 'cloudy'
    return mapping.get(emotion, 'cloudy')
