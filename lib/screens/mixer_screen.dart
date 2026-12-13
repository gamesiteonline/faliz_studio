// FALIZ STUDIO — MIXER: per-track strips, pan, sends and master bus.
import 'package:flutter.material.dart';

import '../state/app_state.dart';
import '../theme/faliz_theme.dart';
import '../widgets/faliz_widgets.dart';

class MixerScreen extends StatelessWidget {
  const MixerScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final s = AppState.instance;
    return Column(
      crossAxisAlignment: CrossAxisAlignment.stretch,
      children: [
        const Padding(
          padding: EdgeInsets.fromLTRB(14, 14, 14, 8),
          child: SectionTitle('Mixer', subtitle: 'CHANNEL STRIPS · MASTER BUS'),
        ),
        Expanded(
          child: ListView(
            scrollDirection: Axis.horizontal,
            padding: const EdgeInsets.fromLTRB(14, 4, 14, 16),
            children: [
              for (final t in s.tracks) _Strip(track: t),
              _MasterStrip(state: s),
            ],
          ),
        ),
      ],
    );
  }
}

class _Strip extends StatelessWidget {
  const _Strip({required this.track});

  final TrackInfo track;

  @override
  Widget build(BuildContext context) {
    final s = AppState.instance;
    final selected = s.selectedTrackId == track.id;
    return GestureDetector(
      onTap: () => s.selectTrack(track.id),
      child: Container(
        width: 82,
        margin: const EdgeInsets.only(right: 8),
        decoration: BoxDecoration(
          color: FalizColors.panel,
          borderRadius: BorderRadius.circular(11),
          border: Border.all(
            color: selected
                ? track.color.withValues(alpha: 0.7)
                : FalizColors.panelEdge,
          ),
        ),
        child: Column(
          children: [
            Container(
              padding: const EdgeInsets.fromLTRB(6, 7, 6, 6),
              decoration: BoxDecoration(
                color: track.color.withValues(alpha: 0.12),
                borderRadius:
                    const BorderRadius.vertical(top: Radius.circular(10)),
                border: Border(
                  bottom: BorderSide(
                      color: track.color.withValues(alpha: 0.3)),
                ),
              ),
              child: Column(
                children: [
                  Text(
                    track.name.toUpperCase(),
                    maxLines: 1,
                    overflow: TextOverflow.ellipsis,
                    style: TextStyle(
                      fontSize: 9,
                      fontWeight: FontWeight.w800,
                      letterSpacing: 0.6,
                      color: track.color,
                    ),
                  ),
                  Text(
                    track.typeLabel,
                    style: const TextStyle(
                      fontSize: 6.5,
                      letterSpacing: 1.2,
                      color: FalizColors.muted,
                    ),
                  ),
                ],
              ),
            ),
            const SizedBox(height: 6),
            Row(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                _MiniButton(
                  label: 'M',
                  on: track.mute,
                  color: FalizColors.red,
                  onTap: () => s.toggleMute(track.id),
                ),
                const SizedBox(width: 4),
                _MiniButton(
                  label: 'S',
                  on: track.solo,
                  color: FalizColors.amber,
                  onTap: () => s.toggleSolo(track.id),
                ),
              ],
            ),
            const SizedBox(height: 6),
            FalizKnob(
              label: 'pan',
              value: track.pan,
              size: 38,
              color: FalizColors.cyan,
              display: track.pan < 0.45
                  ? 'L${((0.5 - track.pan) * 200).round()}'
                  : track.pan > 0.55
                      ? 'R${((track.pan - 0.5) * 200).round()}'
                      : 'C',
              onChanged: (x) => s.setTrackPan(track.id, x),
            ),
            const SizedBox(height: 4),
            Expanded(
              child: Row(
                mainAxisAlignment: MainAxisAlignment.center,
                children: [
                  RotatedBox(
                    quarterTurns: 3,
                    child: SizedBox(
                      width: 130,
                      child: Slider(
                        value: track.volume.clamp(0.0, 1.0),
                        onChanged: (x) => s.setTrackVolume(track.id, x),
                      ),
                    ),
                  ),
                  const SizedBox(width: 2),
                  LevelMeter(
                    level: track.peakL > track.peakR
                        ? track.peakL
                        : track.peakR,
                    height: 128,
                    width: 8,
                  ),
                ],
              ),
            ),
            Padding(
              padding: const EdgeInsets.only(bottom: 6),
              child: Text(
                '${(track.volume * 100).round()}%',
                style: const TextStyle(
                  fontSize: 8,
                  fontWeight: FontWeight.w700,
                  color: FalizColors.muted,
                  fontFeatures: [FontFeature.tabularFigures()],
                ),
              ),
            ),
            GestureDetector(
              onTap: () => s.removeTrack(track.id),
              child: const Padding(
                padding: EdgeInsets.only(bottom: 7),
                child: Icon(Icons.delete_outline_rounded,
                    size: 14, color: FalizColors.muted),
              ),
            ),
          ],
        ),
      ),
    );
  }
}

class _MasterStrip extends StatelessWidget {
  const _MasterStrip({required this.state});

  final AppState state;

  @override
  Widget build(BuildContext context) {
    return Container(
      width: 96,
      decoration: BoxDecoration(
        gradient: const LinearGradient(
          begin: Alignment.topCenter,
          end: Alignment.bottomCenter,
          colors: [FalizColors.panelHi, FalizColors.panel],
        ),
        borderRadius: BorderRadius.circular(11),
        border: Border.all(color: FalizColors.purple.withValues(alpha: 0.55)),
        boxShadow: [
          BoxShadow(
            color: FalizColors.purple.withValues(alpha: 0.15),
            blurRadius: 16,
          ),
        ],
      ),
      child: Column(
        children: [
          Container(
            width: double.infinity,
            padding: const EdgeInsets.symmetric(vertical: 8),
            decoration: BoxDecoration(
              color: FalizColors.purple.withValues(alpha: 0.16),
              borderRadius:
                  const BorderRadius.vertical(top: Radius.circular(10)),
            ),
            child: const Column(
              children: [
                Text(
                  'MASTER',
                  style: TextStyle(
                    fontSize: 9.5,
                    fontWeight: FontWeight.w900,
                    letterSpacing: 1.5,
                    color: FalizColors.purple,
                  ),
                ),
                Text(
                  'STEREO OUT',
                  style: TextStyle(
                    fontSize: 6.5,
                    letterSpacing: 1.2,
                    color: FalizColors.muted,
                  ),
                ),
              ],
            ),
          ),
          const SizedBox(height: 8),
          Row(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              Text(
                state.lufs.toStringAsFixed(1),
                style: const TextStyle(
                  fontSize: 15,
                  fontWeight: FontWeight.w900,
                  color: FalizColors.cyan,
                ),
              ),
              const SizedBox(width: 3),
              const Text('LUFS',
                  style: TextStyle(
                      fontSize: 7, color: FalizColors.muted)),
            ],
          ),
          const SizedBox(height: 8),
          Expanded(
            child: Row(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                RotatedBox(
                  quarterTurns: 3,
                  child: SizedBox(
                    width: 140,
                    child: Slider(
                      value: state.masterVolume.clamp(0.0, 1.5),
                      max: 1.5,
                      onChanged: state.setMasterVolume,
                    ),
                  ),
                ),
                const SizedBox(width: 2),
                LevelMeter(level: state.peakL, height: 136, width: 8),
                const SizedBox(width: 3),
                LevelMeter(level: state.peakR, height: 136, width: 8),
              ],
            ),
          ),
          Padding(
            padding: const EdgeInsets.only(bottom: 8),
            child: Text(
              '${(state.masterVolume * 100).round()}%',
              style: const TextStyle(
                fontSize: 8.5,
                fontWeight: FontWeight.w800,
                color: FalizColors.purple,
                fontFeatures: [FontFeature.tabularFigures()],
              ),
            ),
          ),
        ],
      ),
    );
  }
}

class _MiniButton extends StatelessWidget {
  const _MiniButton({
    required this.label,
    required this.on,
    required this.color,
    required this.onTap,
  });

  final String label;
  final bool on;
  final Color color;
  final VoidCallback onTap;

  @override
  Widget build(BuildContext context) {
    return GestureDetector(
      onTap: onTap,
      child: Container(
        width: 22,
        height: 20,
        alignment: Alignment.center,
        decoration: BoxDecoration(
          color: on ? color.withValues(alpha: 0.25) : FalizColors.bg,
          borderRadius: BorderRadius.circular(4),
          border: Border.all(color: on ? color : FalizColors.panelEdge),
        ),
        child: Text(
          label,
          style: TextStyle(
            fontSize: 9,
            fontWeight: FontWeight.w900,
            color: on ? color : FalizColors.muted,
          ),
        ),
      ),
    );
  }
}
