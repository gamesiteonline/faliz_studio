// FALIZ STUDIO — EFFECTS: master insert chain (19 built-in FX types).
import 'package:flutter.material.dart';

import '../ffi/faliz_engine.dart';
import '../state/app_state.dart';
import '../theme/faliz_theme.dart';
import '../widgets/faliz_widgets.dart';

const _fxLabels = <FalizFx, String>{
  FalizFx.eq: 'PARAMETRIC EQ',
  FalizFx.compressor: 'COMPRESSOR',
  FalizFx.limiter: 'LIMITER',
  FalizFx.gate: 'NOISE GATE',
  FalizFx.reverb: 'REVERB',
  FalizFx.delay: 'DELAY',
  FalizFx.chorus: 'CHORUS',
  FalizFx.flanger: 'FLANGER',
  FalizFx.phaser: 'PHASER',
  FalizFx.distortion: 'DISTORTION',
  FalizFx.saturation: 'SATURATION',
  FalizFx.stereoWidth: 'STEREO WIDTH',
  FalizFx.transient: 'TRANSIENT',
  FalizFx.deesser: 'DE-ESSER',
  FalizFx.tremolo: 'TREMOLO',
  FalizFx.autopan: 'AUTO PAN',
};

class EffectsScreen extends StatefulWidget {
  const EffectsScreen({super.key});

  @override
  State<EffectsScreen> createState() => _EffectsScreenState();
}

class _EffectsScreenState extends State<EffectsScreen> {
  final AppState s = AppState.instance;
  final Map<int, double> _mix = {};

  @override
  Widget build(BuildContext context) {
    return SingleChildScrollView(
      padding: const EdgeInsets.fromLTRB(14, 14, 14, 24),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          SectionTitle(
            'Effects',
            subtitle: 'MASTER INSERT CHAIN · REAL-TIME DSP',
            trailing: Text(
              '${s.masterFx.length} ACTIVE',
              style: const TextStyle(
                fontSize: 9,
                letterSpacing: 1.3,
                color: FalizColors.green,
              ),
            ),
          ),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Insert chain',
            trailing: const Text(
              'SERIAL',
              style: TextStyle(
                fontSize: 8,
                letterSpacing: 1.3,
                color: FalizColors.muted,
              ),
            ),
            child: s.masterFx.isEmpty
                ? const Padding(
                    padding: EdgeInsets.symmetric(vertical: 8),
                    child: Text(
                      'Chain is empty. Add an effect below.',
                      style: TextStyle(fontSize: 11, color: FalizColors.muted),
                    ),
                  )
                : Column(
                    children: [
                      for (var i = 0; i < s.masterFx.length; i++)
                        _fxCard(i, s.masterFx[i]),
                    ],
                  ),
          ),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Add effect',
            accent: FalizColors.cyan,
            child: Wrap(
              spacing: 7,
              runSpacing: 7,
              children: [
                for (final entry in _fxLabels.entries)
                  FalizChip(
                    label: entry.value,
                    color: FalizColors.cyan,
                    icon: Icons.add_rounded,
                    onTap: () => setState(() {
                      s.addMasterFx(entry.key);
                      if (s.masterFx.isNotEmpty) {
                        _mix[s.masterFx.last.id] = entry.key == FalizFx.reverb
                            ? 0.22
                            : 0.5;
                      }
                    }),
                  ),
              ],
            ),
          ),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Chain metering',
            accent: FalizColors.purple,
            child: Row(
              children: [
                Expanded(
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      MeterLabel('input peak L',
                          value: s.peakL.toStringAsFixed(3)),
                      const SizedBox(height: 5),
                      LevelMeter(
                          level: s.peakL, vertical: false, width: 6, height: 140),
                    ],
                  ),
                ),
                const SizedBox(width: 10),
                Expanded(
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      MeterLabel('input peak R',
                          value: s.peakR.toStringAsFixed(3)),
                      const SizedBox(height: 5),
                      LevelMeter(
                          level: s.peakR,
                          vertical: false,
                          width: 6,
                          height: 140,
                          segments: 18),
                    ],
                  ),
                ),
                const SizedBox(width: 14),
                Column(
                  children: [
                    Text(
                      s.lufs.toStringAsFixed(1),
                      style: const TextStyle(
                        fontSize: 22,
                        fontWeight: FontWeight.w900,
                        color: FalizColors.cyan,
                      ),
                    ),
                    const Text(
                      'LUFS EST.',
                      style: TextStyle(
                        fontSize: 8,
                        letterSpacing: 1.3,
                        color: FalizColors.muted,
                      ),
                    ),
                  ],
                ),
              ],
            ),
          ),
        ],
      ),
    );
  }

  Widget _fxCard(int index, MasterFx fx) {
    final mix = _mix[fx.id] ?? 0.5;
    return Container(
      margin: const EdgeInsets.only(bottom: 8),
      padding: const EdgeInsets.all(10),
      decoration: BoxDecoration(
        color: FalizColors.bg.withValues(alpha: 0.45),
        borderRadius: BorderRadius.circular(9),
        border: Border.all(
          color: fx.enabled
              ? FalizColors.purple.withValues(alpha: 0.45)
              : FalizColors.gridLine,
        ),
      ),
      child: Row(
        children: [
          SizedBox(
            width: 22,
            child: Text(
              '${index + 1}'.padLeft(2, '0'),
              style: const TextStyle(
                fontSize: 10,
                fontWeight: FontWeight.w900,
                color: FalizColors.muted,
              ),
            ),
          ),
          Expanded(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(
                  _fxLabels[fx.type] ?? fx.type.name.toUpperCase(),
                  style: TextStyle(
                    fontSize: 11.5,
                    fontWeight: FontWeight.w800,
                    letterSpacing: 0.8,
                    color: fx.enabled ? FalizColors.text : FalizColors.muted,
                  ),
                ),
                Text(
                  fx.enabled ? 'ONLINE' : 'BYPASSED',
                  style: TextStyle(
                    fontSize: 7.5,
                    letterSpacing: 1.3,
                    fontWeight: FontWeight.w700,
                    color: fx.enabled ? FalizColors.green : FalizColors.muted,
                  ),
                ),
              ],
            ),
          ),
          FalizKnob(
            label: 'mix',
            value: mix,
            size: 44,
            color: FalizColors.cyan,
            onChanged: (x) {
              setState(() => _mix[fx.id] = x);
              s.setFxParam(fx.id, FxParam.mix, x);
            },
          ),
          const SizedBox(width: 8),
          GestureDetector(
            onTap: () => setState(() => s.toggleFx(fx.type)),
            child: Container(
              padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 5),
              decoration: BoxDecoration(
                color: fx.enabled
                    ? FalizColors.green.withValues(alpha: 0.15)
                    : FalizColors.panel,
                borderRadius: BorderRadius.circular(5),
                border: Border.all(
                  color: fx.enabled
                      ? FalizColors.green.withValues(alpha: 0.6)
                      : FalizColors.panelEdge,
                ),
              ),
              child: Text(
                fx.enabled ? 'ON' : 'OFF',
                style: TextStyle(
                  fontSize: 8,
                  fontWeight: FontWeight.w900,
                  letterSpacing: 1,
                  color: fx.enabled ? FalizColors.green : FalizColors.muted,
                ),
              ),
            ),
          ),
          const SizedBox(width: 6),
          GestureDetector(
            onTap: () => setState(() => s.removeFx(fx.id)),
            child: const Icon(Icons.close_rounded,
                size: 16, color: FalizColors.red),
          ),
        ],
      ),
    );
  }
}
