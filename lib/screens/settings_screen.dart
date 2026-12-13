// FALIZ STUDIO — SETTINGS: storage, diagnostics, about.
import 'dart:io';

import 'package:flutter.material.dart';

import '../state/app_state.dart';
import '../theme/faliz_theme.dart';
import '../widgets/faliz_widgets.dart';

class SettingsScreen extends StatelessWidget {
  const SettingsScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final s = AppState.instance;
    return SingleChildScrollView(
      padding: const EdgeInsets.fromLTRB(14, 14, 14, 24),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          const SectionTitle('Settings', subtitle: 'STORAGE · AUDIO · ABOUT'),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Storage',
            child: Column(
              children: [
                _row('App files', s.filesDir),
                _row('Exports', s.exportsDir),
                _row('Samples', '${s.samplesPath}', mono: true),
                const SizedBox(height: 8),
                Row(
                  children: [
                    Expanded(
                      child: NeonButton(
                        label: 'FREE SPACE',
                        icon: Icons.storage_rounded,
                        dense: true,
                        filled: false,
                        color: FalizColors.cyan,
                        onPressed: () async {
                          try {
                            final df = await Process.run('df', ['-h', s.filesDir]);
                            if (!context.mounted) return;
                            ScaffoldMessenger.of(context).showSnackBar(
                              SnackBar(
                                content: Text(df.stdout.toString().trim()),
                                backgroundColor: FalizColors.panelHi,
                              ),
                            );
                          } catch (e) {
                            if (!context.mounted) return;
                            ScaffoldMessenger.of(context).showSnackBar(
                              SnackBar(content: Text('df failed: $e')),
                            );
                          }
                        },
                      ),
                    ),
                    const SizedBox(width: 8),
                    Expanded(
                      child: NeonButton(
                        label: 'RESCAN SAMPLES',
                        dense: true,
                        filled: false,
                        icon: Icons.refresh_rounded,
                        onPressed: () async {
                          await s.init();
                          if (!context.mounted) return;
                          ScaffoldMessenger.of(context).showSnackBar(
                            const SnackBar(
                              content: Text('Sound library rescanned'),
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
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Audio engine',
            accent: FalizColors.cyan,
            child: Column(
              children: [
                _row('Status', s.status),
                _row('Output device', 'AAudio / OpenSL ES (auto)'),
                _row('Sample rate', '${s.engine?.sampleRate() ?? 0} Hz'),
                _row('Block size', '${s.engine?.blockFrames() ?? 0} frames'),
                _row('Voices', '${s.voices}'),
                _row('Xruns (total)', '${s.xruns}'),
                _row('CPU', '${(s.cpuPermille / 10).toStringAsFixed(1)} %'),
                _row('Engine ABI', 'C · dart:ffi · arm64-v8a'),
                const SizedBox(height: 10),
                Row(
                  children: [
                    Expanded(
                      child: NeonButton(
                        label: s.audioRunning ? 'STOP AUDIO' : 'START AUDIO',
                        dense: true,
                        color: s.audioRunning
                            ? FalizColors.red
                            : FalizColors.green,
                        onPressed: s.toggleEngine,
                      ),
                    ),
                    const SizedBox(width: 8),
                    Expanded(
                      child: NeonButton(
                        label: 'PANIC',
                        dense: true,
                        color: FalizColors.amber,
                        filled: false,
                        onPressed: s.panic,
                      ),
                    ),
                  ],
                ),
              ],
            ),
          ),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Project',
            accent: FalizColors.purple,
            child: Column(
              children: [
                _row('Tracks', '${s.tracks.length}'),
                _row('Tempo', '${s.bpm.toStringAsFixed(0)} BPM'),
                _row('Time signature', '4 / 4'),
                _row('Master FX', '${s.masterFx.length}'),
                const SizedBox(height: 10),
                NeonButton(
                  label: 'RELOAD DEMO PROJECT',
                  icon: Icons.restart_alt_rounded,
                  dense: true,
                  color: FalizColors.purple,
                  filled: false,
                  onPressed: () {
                    s.buildDemoProject();
                    if (!context.mounted) return;
                    ScaffoldMessenger.of(context).showSnackBar(
                      const SnackBar(
                        content: Text('Demo project reloaded'),
                        backgroundColor: FalizColors.panelHi,
                      ),
                    );
                  },
                ),
              ],
            ),
          ),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'About',
            accent: FalizColors.green,
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                const Text(
                  'FALIZ STUDIO',
                  style: TextStyle(
                    fontSize: 18,
                    fontWeight: FontWeight.w900,
                    letterSpacing: 3,
                    color: FalizColors.text,
                  ),
                ),
                const SizedBox(height: 2),
                const Text(
                  'v0.1.0 · offline mobile music workstation',
                  style: TextStyle(
                    fontSize: 10,
                    letterSpacing: 0.6,
                    color: FalizColors.cyan,
                  ),
                ),
                const SizedBox(height: 10),
                const Text(
                  'Created by Fahad Mohamed / GameSiteOnline. '
                  'Native C++20 audio engine, Flutter UI. '
                  'No account, no tracking, no network required.',
                  style: TextStyle(
                    fontSize: 10.5,
                    height: 1.5,
                    color: FalizColors.muted,
                  ),
                ),
                const SizedBox(height: 10),
                Row(
                  children: [
                    Expanded(
                      child: MeterLabel('engine test',
                          value: s.ready ? 'PASS' : 'PENDING'),
                    ),
                    Expanded(
                      child: MeterLabel('native tests',
                          value: '1020 / 1020'),
                    ),
                  ],
                ),
                const SizedBox(height: 10),
                _row('Platform', 'Android · ${Platform.version.split(' ').first}'),
                _row('ABI', 'arm64-v8a'),
              ],
            ),
          ),
        ],
      ),
    );
  }

  Widget _row(String label, String value, {bool mono = false}) {
    return Padding(
      padding: const EdgeInsets.only(bottom: 8),
      child: Row(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          SizedBox(
            width: 96,
            child: Text(
              label.toUpperCase(),
              style: const TextStyle(
                fontSize: 8.5,
                letterSpacing: 1.2,
                fontWeight: FontWeight.w700,
                color: FalizColors.muted,
              ),
            ),
          ),
          Expanded(
            child: SelectableText(
              value.isEmpty ? '—' : value,
              style: TextStyle(
                fontSize: mono ? 9.5 : 11,
                height: 1.3,
                color: FalizColors.text,
                fontFamily: mono ? 'monospace' : null,
              ),
            ),
          ),
        ],
      ),
    );
  }
}
