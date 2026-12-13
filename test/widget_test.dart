import 'package:faliz_studio/audio/sound_library.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  test('sound library exposes the full built-in drum kit', () {
    expect(SoundLibrary.drumOrder.length, 16);
    expect(SoundLibrary.drumOrder.first, 'Kick 808');
  });
}
