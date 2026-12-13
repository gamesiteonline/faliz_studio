// FALIZ STUDIO — HOME: engine status, demo project, quick actions.
import 'package:flutter.material.dart';

import '../state/app_state.dart';
import '../theme/faliz_theme.dart';
import '../widgets/faliz_widgets.dart';

class HomeScreen extends StatelessWidget {
  const HomeScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final s = AppState.instance;
    return SingleChildScrollView(
      padding: const EdgeInsets.fromLTRB(14, 16, 14, 24),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          const _Hero(),
          const SizedBox(height: 18),
          FalizPanel(
            title: 'Audio engine',
            trailing: Row(
              mainAxisSize: MainAxisSize.min,
              children: [
                StatusDot(on: s.audioRunning),
                const SizedBox(width: 6),
                Text(
                  s.status,
                  style: TextStyle(
                    fontSize: 9,
                    fontWeight: FontWeight.w800,
                    letterSpacing: 1.2,
                    color: s.audioRunning
                        ? FalizColors.green
                        : FalizColors.amber,
                  ),
                ),
              ],
            ),
            child: Column(
              children: [
                Row(
                  children: [
                    Expanded(
                      child: _Stat(
                        label: 'Sample rate',
                        value: '${s.engine?.sampleRate() ?? 48000}',
                        unit: 'Hz',
                        color: FalizColors.cyan,
                      ),
                    ),
                    Expanded(
                      child: _Stat(
                        label: 'Block',
                        value: '${s.engine?.blockFrames() ?? 256}',
                        unit: 'frames',
                        color: FalizColors.purple,
                      ),
                    ),
                    Expanded(
                      child: _Stat(
                        label: 'Voices',
                        value: '${s.voices}',
                        unit: 'active',
                        color: FalizColors.green,
                      ),
                    ),
                  ],
                ),
                const SizedBox(height: 14),
                Row(
                  children: [
                    Expanded(
                      child: _Stat(
                        label: 'CPU',
                        value: (s.cpuPermille / 10).toStringAsFixed(1),
                        unit: '%',
                        color: FalizColors.amber,
                      ),
                    ),
                    Expanded(
                      child: _Stat(
                        label: 'Xruns',
                        value: '${s.xruns}',
                        unit: 'total',
                        color: s.xruns == 0
                            ? FalizColors.green
                            : FalizColors.red,
                      ),
                    ),
                    Expanded(
                      child: _Stat(
                        label: 'LUFS',
                        value: s.lufs.toStringAsFixed(1),
                        unit: 'est.',
                        color: FalizColors.pink,
                      ),
                    ),
                  ],
                ),
                if (s.lastError.isNotEmpty) ...[
                  const SizedBox(height: 12),
                  Container(
                    width: double.infinity,
                    padding: const EdgeInsets.all(8),
                    decoration: BoxDecoration(
                      color: FalizColors.red.withValues(alpha: 0.1),
                      borderRadius: BorderRadius.circular(8),
                      border: Border.all(
                          color: FalizColors.red.withValues(alpha: 0.35)),
                    ),
                    child: Text(
                      s.lastError,
                      style: const TextStyle(
                        fontSize: 10,
                        color: FalizColors.red,
                      ),
                    ),
                  ),
                ],
                const SizedBox(height: 14),
                Row(
                  children: [
                    Expanded(
                      child: NeonButton(
                        label: s.audioRunning ? 'STOP AUDIO' : 'START AUDIO',
                        icon: s.audioRunning
                            ? Icons.power_settings_new_rounded
                            : Icons.play_circle_fill_rounded,
                        color: s.audioRunning
                            ? FalizColors.red
                            : FalizColors.green,
                        onPressed: s.toggleEngine,
                      ),
                    ),
                    const SizedBox(width: 8),
                    Expanded(
                      child: NeonButton(
                        label: 'TEST TONE',
                        icon: Icons.waves_rounded,
                        color: FalizColors.cyan,
                        filled: false,
                        onPressed: s.testTone,
                      ),
                    ),
                    const SizedBox(width: 8),
                    NeonButton(
                      label: 'PANIC',
                      icon: Icons.flash_off_rounded,
                      color: FalizColors.amber,
                      filled: false,
                      dense: true,
                      onPressed: s.panic,
                    ),
                  ],
                ),
              ],
            ),
          ),
          const SizedBox(height: 14),
          FalizPanel(
            title: 'Demo project',
            accent: FalizColors.cyan,
            trailing: Text(
              '${s.tracks.length} tracks',
              style: const TextStyle(
                fontSize: 9,
                letterSpacing: 1,
                color: FalizColors.muted,
              ),
            ),
            child: Column(
              children: [
                Row(
                  children: [
                    Expanded(
                      child: Column(
                        crossAxisAlignment: CrossAxisAlignment.start,
                        children: [
                          const Text(
                            'NEON NIGHTS',
                            style: TextStyle(
                              fontSize: 16,
                              fontWeight: FontWeight.w900,
                              letterSpacing: 2.5,
                              color: FalizColors.text,
                            ),
                          ),
                          const SizedBox(height: 2),
                          Text(
                            '8 bars · A minor · synth, bass and drums',
                            style: Theme.of(context).textTheme.bodySmall,
                          ),
                        ],
                      ),
                    ),
                    LevelMeter(
                      level: s.peakL > s.peakR ? s.peakL : s.peakR,
                      height: 44,
                      width: 10,
                    ),
                  ],
                ),
                const SizedBox(height: 12),
                Wrap(
                  spacing: 8,
                  runSpacing: 8,
                  children: s.tracks
                      .map((t) => FalizChip(
                            label: t.name,
                            color: t.color,
                            selected: t.id == s.selectedTrackId,
                            onTap: () => s.selectTrack(t.id),
                          ))
                      .toList(),
                ),
                const SizedBox(height: 14),
                Row(
                  children: [
                    Expanded(
                      child: NeonButton(
                        label: s.playing ? 'PAUSE' : 'PLAY DEMO',
                        icon: s.playing
                            ? Icons.pause_rounded
                            : Icons.play_arrow_rounded,
                        onPressed: s.toggleTransport,
                      ),
                    ),
                    const SizedBox(width: 8),
                    Expanded(
                      child: NeonButton(
                        label: 'RENDER MIX',
                        icon: Icons.save_alt_rounded,
                        color: FalizColors.green,
                        filled: false,
                        onPressed: () async {
                          final path = await s.renderMix();
                          if (!context.mounted) return;
                          ScaffoldMessenger.of(context).showSnackBar(
                            SnackBar(
                              content: Text(path == null
                                  ? 'Render failed: ${s.lastError}'
                                  : 'Exported: $path'),
                              backgroundColor: FalizColors.panelHi,
                            ),
                          );
                        },
                      ),
                    ),
                  ],
                ),
              ],
            ),
          ),
          const SizedBox(height: 14),
          Row(
            children: const [
              Expanded(
                child: _TipCard(
                  icon: Icons.timeline_rounded,
                  title: 'Studio',
                  text: 'Arrange lanes, program the step sequencer and jam on the keyboard.',
                  color: FalizColors.purple,
                ),
              ),
              SizedBox(width: 10),
              Expanded(
                child: _TipCard(
                  icon: Icons.piano_rounded,
                  title: 'Instruments',
                  text: 'Shape the synth: oscillators, ladder filter, envelopes and presets.',
                  color: FalizColors.cyan,
                ),
              ),
            ],
          ),
          const SizedBox(height: 10),
          Row(
            children: const [
              Expanded(
                child: _TipCard(
                  icon: Icons.tune_rounded,
                  title: 'Mixer',
                  text: 'Balance every track, then glue the master with FX and the limiter.',
                  color: FalizColors.pink,
                ),
              ),
              SizedBox(width: 10),
              Expanded(
                child: _TipCard(
                  icon: Icons.multitrack_audio_rounded,
                  title: 'Mastering',
                  text: 'Check LUFS, set the ceiling and export a 24-bit WAV mixdown.',
                  color: FalizColors.green,
                ),
              ),
            ],
          ),
          const SizedBox(height: 20),
          const Center(
            child: Text(
              'FALIZ STUDIO v0.1.0 · by Fahad Mohamed / GameSiteOnline',
              style: TextStyle(
                fontSize: 9,
                letterSpacing: 1.4,
                color: FalizColors.muted,
              ),
            ),
          ),
        ],
      ),
    );
  }
}

class _Hero extends StatelessWidget {
  const _Hero();

  @override
  Widget build(BuildContext context) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          crossAxisAlignment: CrossAxisAlignment.end,
          children: [
            ShaderMask(
              shaderCallback: (rect) => const LinearGradient(
                begin: Alignment.topLeft,
                end: Alignment.bottomRight,
                colors: [FalizColors.cyan, FalizColors.purple, FalizColors.pink],
              ).createShader(rect),
              child: const Text(
                'FALIZ',
                style: TextStyle(
                  fontSize: 46,
                  height: 1,
                  fontWeight: FontWeight.w900,
                  letterSpacing: 3,
                  color: Colors.white,
                ),
              ),
            ),
            const SizedBox(width: 8),
            const Padding(
              padding: EdgeInsets.only(bottom: 5),
              child: Text(
                'STUDIO',
                style: TextStyle(
                  fontSize: 14,
                  fontWeight: FontWeight.w800,
                  letterSpacing: 6,
                  color: FalizColors.text,
                ),
              ),
            ),
          ],
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            Container(
              padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 3),
              decoration: BoxDecoration(
                color: FalizColors.purple.withValues(alpha: 0.14),
                borderRadius: BorderRadius.circular(5),
                border: Border.all(
                    color: FalizColors.purple.withValues(alpha: 0.4)),
              ),
              child: const Text(
                'OFFLINE DAW',
                style: TextStyle(
                  fontSize: 8,
                  fontWeight: FontWeight.w800,
                  letterSpacing: 1.6,
                  color: FalizColors.purple,
                ),
              ),
            ),
            const SizedBox(width: 6),
            Container(
              padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 3),
              decoration: BoxDecoration(
                color: FalizColors.cyan.withValues(alpha: 0.1),
                borderRadius: BorderRadius.circular(5),
                border: Border.all(
                    color: FalizColors.cyan.withValues(alpha: 0.35)),
              ),
              child: const Text(
                'C++ NATIVE ENGINE',
                style: TextStyle(
                  fontSize: 8,
                  fontWeight: FontWeight.w800,
                  letterSpacing: 1.4,
                  color: FalizColors.cyan,
                ),
              ),
            ),
          ],
        ),
      ],
    );
  }
}

class _Stat extends StatelessWidget {
  const _Stat({
    required this.label,
    required this.value,
    required this.unit,
    required this.color,
  });

  final String label;
  final String value;
  final String unit;
  final Color color;

  @override
  Widget build(BuildContext context) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Text(
          label.toUpperCase(),
          style: const TextStyle(
            fontSize: 8,
            letterSpacing: 1.2,
            fontWeight: FontWeight.w700,
            color: FalizColors.muted,
          ),
        ),
        const SizedBox(height: 3),
        Row(
          crossAxisAlignment: CrossAxisAlignment.baseline,
          textBaseline: TextBaseline.alphabetic,
          children: [
            Text(
              value,
              style: TextStyle(
                fontSize: 17,
                fontWeight: FontWeight.w900,
                color: color,
                fontFeatures: const [FontFeature.tabularFigures()],
              ),
            ),
            const SizedBox(width: 3),
            Text(
              unit,
              style: const TextStyle(
                fontSize: 8.5,
                color: FalizColors.muted,
              ),
            ),
          ],
        ),
      ],
    );
  }
}

class _TipCard extends StatelessWidget {
  const _TipCard({
    required this.icon,
    required this.title,
    required this.text,
    required this.color,
  });

  final IconData icon;
  final String title;
  final String text;
  final Color color;

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.all(12),
      decoration: BoxDecoration(
        color: FalizColors.panel,
        borderRadius: BorderRadius.circular(12),
        border: Border.all(color: color.withValues(alpha: 0.25)),
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Icon(icon, size: 18, color: color),
          const SizedBox(height: 8),
          Text(
            title.toUpperCase(),
            style: TextStyle(
              fontSize: 11,
              fontWeight: FontWeight.w800,
              letterSpacing: 1.5,
              color: color,
            ),
          ),
          const SizedBox(height: 4),
          Text(
            text,
            style: const TextStyle(
              fontSize: 10,
              height: 1.35,
              color: FalizColors.muted,
            ),
          ),
        ],
      ),
    );
  }
}
