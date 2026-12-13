// FALIZ STUDIO — MASTERING: loudness, ceiling and WAV mixdown.
import 'package:flutter.material.dart';

import '../state/app_state.dart';
import '../theme/faliz_theme.dart';
import '../widgets/faliz_widgets.dart';

class MasteringScreen extends StatefulWidget {
  const MasteringScreen({super.key});

  @override
  State<MasteringScreen> createState() => _MasteringScreenState();
}

class _MasteringScreenState extends State<MasteringScreen> {
  final AppState s = AppState.instance;
  bool _rendering = false;
  String? _lastPath;

  @override
  Widget build(BuildContext context) {
    final peak = s.peakL > s.peakR ? s.peakL : s.peakR;
    return SingleChildScrollView(
      padding: const EdgeInsets.fromLTRB(14, 14, 14, 24),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          const SectionTitle('Mastering',
              subtitle: 'LOUDNESS · CEILING · 24-BIT EXPORT'),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Output',
            trailing: Text(
              '${s.engine?.sampleRate() ?? 48000} HZ · 2 CH',
              style: const TextStyle(
                fontSize: 8.5,
                letterSpacing: 1.2,
                color: FalizColors.muted,
              ),
            ),
            child: Row(
              children: [
                Expanded(
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      const Text(
                        'INTEGRATED (EST.)',
                        style: TextStyle(
                          fontSize: 8,
                          letterSpacing: 1.5,
                          color: FalizColors.muted,
                        ),
                      ),
                      Text(
                        s.lufs.toStringAsFixed(1),
                        style: const TextStyle(
                          fontSize: 44,
                          height: 1.05,
                          fontWeight: FontWeight.w900,
                          color: FalizColors.cyan,
                          fontFeatures: [FontFeature.tabularFigures()],
                        ),
                      ),
                      const Text(
                        'LUFS',
                        style: TextStyle(
                          fontSize: 9,
                          letterSpacing: 3,
                          color: FalizColors.muted,
                        ),
                      ),
                    ],
                  ),
                ),
                Column(
                  children: [
                    Row(
                      children: [
                        LevelMeter(level: s.peakL, height: 120, width: 10),
                        const SizedBox(width: 5),
                        LevelMeter(level: s.peakR, height: 120, width: 10),
                      ],
                    ),
                    const SizedBox(height: 5),
                    Text(
                      'PEAK ${peak.toStringAsFixed(2)}',
                      style: TextStyle(
                        fontSize: 8,
                        fontWeight: FontWeight.w800,
                        letterSpacing: 1,
                        color: peak > 0.95
                            ? FalizColors.red
                            : FalizColors.green,
                      ),
                    ),
                  ],
                ),
                const SizedBox(width: 12),
                Column(
                  children: [
                    FalizKnob(
                      label: 'master',
                      value: s.masterVolume,
                      min: 0,
                      max: 1.5,
                      size: 62,
                      color: FalizColors.purple,
                      display: '${(s.masterVolume * 100).round()}%',
                      onChanged: s.setMasterVolume,
                    ),
                    const SizedBox(height: 6),
                    const Text(
                      'LIMITER ON',
                      style: TextStyle(
                        fontSize: 7.5,
                        letterSpacing: 1.2,
                        color: FalizColors.green,
                      ),
                    ),
                  ],
                ),
              ],
            ),
          ),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Chain summary',
            accent: FalizColors.purple,
            child: Column(
              children: [
                for (final fx in s.masterFx)
                  Padding(
                    padding: const EdgeInsets.only(bottom: 7),
                    child: Row(
                      children: [
                        StatusDot(on: fx.enabled),
                        const SizedBox(width: 8),
                        Expanded(
                          child: Text(
                            fx.type.name.toUpperCase(),
                            style: const TextStyle(
                              fontSize: 11,
                              fontWeight: FontWeight.w700,
                              color: FalizColors.text,
                            ),
                          ),
                        ),
                        Text(
                          fx.enabled ? 'ACTIVE' : 'BYPASS',
                          style: TextStyle(
                            fontSize: 8,
                            letterSpacing: 1,
                            color: fx.enabled
                                ? FalizColors.green
                                : FalizColors.muted,
                          ),
                        ),
                      ],
                    ),
                  ),
                if (s.masterFx.isEmpty)
                  const Text(
                    'No master effects. Add them in the Effects tab.',
                    style: TextStyle(fontSize: 11, color: FalizColors.muted),
                  ),
              ],
            ),
          ),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Export mixdown',
            accent: FalizColors.green,
            child: Column(
              children: [
                const Row(
                  children: [
                    Expanded(child: MeterLabel('format', value: 'WAV')),
                    Expanded(child: MeterLabel('depth', value: '24-BIT')),
                    Expanded(child: MeterLabel('rate', value: '44.1K')),
                    Expanded(child: MeterLabel('length', value: '8 BARS')),
                  ],
                ),
                const SizedBox(height: 12),
                NeonButton(
                  label: _rendering ? 'RENDERING…' : 'EXPORT 24-BIT WAV',
                  icon: Icons.save_alt_rounded,
                  color: FalizColors.green,
                  busy: _rendering,
                  onPressed: _rendering
                      ? null
                      : () async {
                          setState(() => _rendering = true);
                          final path = await s.renderMix();
                          if (!mounted) return;
                          setState(() {
                            _rendering = false;
                            _lastPath = path;
                          });
                          ScaffoldMessenger.of(context).showSnackBar(
                            SnackBar(
                              content: Text(path == null
                                  ? 'Export failed: ${s.lastError}'
                                  : 'Saved ${path.split('/').last}'),
                              backgroundColor: FalizColors.panelHi,
                            ),
                          );
                        },
                ),
                if (_lastPath != null) ...[
                  const SizedBox(height: 10),
                  SelectableText(
                    _lastPath!,
                    style: const TextStyle(
                      fontSize: 9.5,
                      height: 1.5,
                      color: FalizColors.green,
                      fontFamily: 'monospace',
                    ),
                  ),
                ] else ...[
                  const SizedBox(height: 8),
                  Text(
                    'Exports land in ${s.exportsDir}',
                    textAlign: TextAlign.center,
                    style: const TextStyle(
                      fontSize: 9,
                      height: 1.4,
                      color: FalizColors.muted,
                    ),
                  ),
                ],
              ],
            ),
          ),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Diagnostics',
            child: Row(
              children: [
                Expanded(
                    child: MeterLabel('voices', value: '${s.voices}')),
                Expanded(child: MeterLabel('xruns', value: '${s.xruns}')),
                Expanded(
                    child: MeterLabel(
                        'cpu', value: '${(s.cpuPermille / 10).toStringAsFixed(1)}%')),
              ],
            ),
          ),
        ],
      ),
    );
  }
}
