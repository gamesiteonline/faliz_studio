// FALIZ STUDIO — INSTRUMENTS: synth engine editor with presets.
import 'package:flutter.material.dart';

import '../ffi/faliz_engine.dart';
import '../state/app_state.dart';
import '../theme/faliz_theme.dart';
import '../widgets/faliz_widgets.dart';

class InstrumentsScreen extends StatelessWidget {
  const InstrumentsScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final s = AppState.instance;
    final melodic = s.tracks.where((t) => t.type == 1).toList();
    if (melodic.isEmpty) {
      return _empty(context, s);
    }
    final current = melodic.firstWhere(
      (t) => t.id == s.selectedTrackId,
      orElse: () => melodic.first,
    );
    return SingleChildScrollView(
      padding: const EdgeInsets.fromLTRB(14, 14, 14, 24),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          const SectionTitle('Instruments',
              subtitle: 'SYNTHESIS · FILTER · ENVELOPES'),
          const SizedBox(height: 12),
          Wrap(
            spacing: 7,
            runSpacing: 7,
            children: [
              for (final t in melodic)
                FalizChip(
                  label: t.name,
                  selected: t.id == current.id,
                  color: t.color,
                  icon: Icons.piano_rounded,
                  onTap: () => s.selectTrack(t.id),
                ),
            ],
          ),
          const SizedBox(height: 12),
          _SynthPanel(key: ValueKey(current.id), trackId: current.id),
        ],
      ),
    );
  }

  Widget _empty(BuildContext context, AppState s) {
    return Center(
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          const Icon(Icons.piano_off_rounded,
              size: 42, color: FalizColors.muted),
          const SizedBox(height: 10),
          const Text('No synth track yet',
              style: TextStyle(color: FalizColors.muted, fontSize: 13)),
          const SizedBox(height: 12),
          NeonButton(
            label: 'ADD SYNTH TRACK',
            icon: Icons.add_rounded,
            onPressed: () => s.addTrack(1),
          ),
        ],
      ),
    );
  }
}

class _SynthPanel extends StatefulWidget {
  const _SynthPanel({super.key, required this.trackId});

  final int trackId;

  @override
  State<_SynthPanel> createState() => _SynthPanelState();
}

class _SynthPanelState extends State<_SynthPanel> {
  final AppState s = AppState.instance;
  final Map<int, double> v = {};
  List<String> presets = [];

  @override
  void initState() {
    super.initState();
    final e = s.engine;
    if (e != null) {
      presets = e.presetNames.split('\n').where((x) => x.isNotEmpty).toList();
    }
    _load();
  }

  void _load() {
    final e = s.engine;
    if (e == null) return;
    for (final p in const [
      InstParam.osc1Wave,
      InstParam.osc2Wave,
      InstParam.osc2Detune,
      InstParam.osc2Level,
      InstParam.unison,
      InstParam.detune,
      InstParam.filterCutoff,
      InstParam.filterReso,
      InstParam.filterEnv,
      InstParam.ampAttack,
      InstParam.ampDecay,
      InstParam.ampSustain,
      InstParam.ampRelease,
      InstParam.lfoRate,
      InstParam.lfoDepth,
      InstParam.volume,
      InstParam.pitch,
    ]) {
      v[p] = e.instrumentGet(widget.trackId, p);
    }
    if (v[InstParam.filterCutoff] == 0) v[InstParam.filterCutoff] = 4200;
    if (v[InstParam.volume] == 0) v[InstParam.volume] = 0.8;
    setState(() {});
  }

  void _set(int param, double value) {
    v[param] = value;
    s.setInstrumentParam(widget.trackId, param, value);
    setState(() {});
  }

  double _val(int p, double fallback) => v[p] ?? fallback;

  @override
  Widget build(BuildContext context) {
    return Column(
      children: [
        FalizPanel(
          title: 'Presets',
          trailing: Text(
            '${presets.length} FACTORY',
            style: const TextStyle(
              fontSize: 8.5,
              letterSpacing: 1.2,
              color: FalizColors.muted,
            ),
          ),
          child: Wrap(
            spacing: 6,
            runSpacing: 6,
            children: [
              for (final name in presets)
                FalizChip(
                  label: name,
                  onTap: () {
                    s.applyPreset(name);
                    _load();
                  },
                ),
            ],
          ),
        ),
        const SizedBox(height: 12),
        FalizPanel(
          title: 'Oscillators',
          accent: FalizColors.cyan,
          child: Column(
            children: [
              MeterLabel('osc 1 waveform',
                  value: _waveName(_val(InstParam.osc1Wave, 1))),
              const SizedBox(height: 6),
              Wrap(
                spacing: 6,
                runSpacing: 6,
                children: [
                  for (var i = 0; i < 5; i++)
                    FalizChip(
                      label: _waveName(i.toDouble()),
                      selected:
                          _val(InstParam.osc1Wave, 1).round() == i,
                      color: FalizColors.cyan,
                      onTap: () => _set(InstParam.osc1Wave, i.toDouble()),
                    ),
                ],
              ),
              const SizedBox(height: 12),
              Row(
                mainAxisAlignment: MainAxisAlignment.spaceEvenly,
                children: [
                  FalizKnob(
                    label: 'detune',
                    value: _val(InstParam.osc2Detune, 0),
                    min: -24,
                    max: 24,
                    display: '${_val(InstParam.osc2Detune, 0).toStringAsFixed(0)} st',
                    color: FalizColors.cyan,
                    onChanged: (x) => _set(InstParam.osc2Detune, x),
                  ),
                  FalizKnob(
                    label: 'osc 2',
                    value: _val(InstParam.osc2Level, 0.3),
                    color: FalizColors.cyan,
                    onChanged: (x) => _set(InstParam.osc2Level, x),
                  ),
                  FalizKnob(
                    label: 'unison',
                    value: _val(InstParam.unison, 1),
                    min: 1,
                    max: 5,
                    steps: 5,
                    display: _val(InstParam.unison, 1).toStringAsFixed(0),
                    color: FalizColors.cyan,
                    onChanged: (x) => _set(InstParam.unison, x.roundToDouble()),
                  ),
                  FalizKnob(
                    label: 'pitch',
                    value: _val(InstParam.pitch, 0),
                    min: -24,
                    max: 24,
                    display: '${_val(InstParam.pitch, 0).toStringAsFixed(0)} st',
                    color: FalizColors.cyan,
                    onChanged: (x) => _set(InstParam.pitch, x),
                  ),
                ],
              ),
            ],
          ),
        ),
        const SizedBox(height: 12),
        FalizPanel(
          title: 'Ladder filter',
          accent: FalizColors.purple,
          child: Row(
            mainAxisAlignment: MainAxisAlignment.spaceEvenly,
            children: [
              FalizKnob(
                label: 'cutoff',
                value: _val(InstParam.filterCutoff, 4200),
                min: 60,
                max: 14000,
                color: FalizColors.purple,
                display: '${(_val(InstParam.filterCutoff, 4200) / 1000).toStringAsFixed(1)}k',
                onChanged: (x) => _set(InstParam.filterCutoff, x),
              ),
              FalizKnob(
                label: 'resonance',
                value: _val(InstParam.filterReso, 0.2),
                color: FalizColors.purple,
                onChanged: (x) => _set(InstParam.filterReso, x),
              ),
              FalizKnob(
                label: 'env amt',
                value: _val(InstParam.filterEnv, 0.4),
                color: FalizColors.purple,
                onChanged: (x) => _set(InstParam.filterEnv, x),
              ),
              FalizKnob(
                label: 'lfo rate',
                value: _val(InstParam.lfoRate, 4.5),
                min: 0.05,
                max: 20,
                color: FalizColors.purple,
                display: '${_val(InstParam.lfoRate, 4.5).toStringAsFixed(1)} hz',
                onChanged: (x) => _set(InstParam.lfoRate, x),
              ),
              FalizKnob(
                label: 'lfo depth',
                value: _val(InstParam.lfoDepth, 0.15),
                color: FalizColors.purple,
                onChanged: (x) => _set(InstParam.lfoDepth, x),
              ),
            ],
          ),
        ),
        const SizedBox(height: 12),
        FalizPanel(
          title: 'Amplitude envelope',
          accent: FalizColors.pink,
          child: Row(
            mainAxisAlignment: MainAxisAlignment.spaceEvenly,
            children: [
              FalizKnob(
                label: 'attack',
                value: _val(InstParam.ampAttack, 0.004),
                min: 0.001,
                max: 2,
                color: FalizColors.pink,
                display: '${(_val(InstParam.ampAttack, 0.004) * 1000).toStringAsFixed(0)}ms',
                onChanged: (x) => _set(InstParam.ampAttack, x),
              ),
              FalizKnob(
                label: 'decay',
                value: _val(InstParam.ampDecay, 0.35),
                min: 0.005,
                max: 3,
                color: FalizColors.pink,
                display: '${(_val(InstParam.ampDecay, 0.35) * 1000).toStringAsFixed(0)}ms',
                onChanged: (x) => _set(InstParam.ampDecay, x),
              ),
              FalizKnob(
                label: 'sustain',
                value: _val(InstParam.ampSustain, 0.9),
                color: FalizColors.pink,
                onChanged: (x) => _set(InstParam.ampSustain, x),
              ),
              FalizKnob(
                label: 'release',
                value: _val(InstParam.ampRelease, 0.25),
                min: 0.005,
                max: 4,
                color: FalizColors.pink,
                display: '${(_val(InstParam.ampRelease, 0.25) * 1000).toStringAsFixed(0)}ms',
                onChanged: (x) => _set(InstParam.ampRelease, x),
              ),
              FalizKnob(
                label: 'level',
                value: _val(InstParam.volume, 0.8),
                color: FalizColors.pink,
                onChanged: (x) => _set(InstParam.volume, x),
              ),
            ],
          ),
        ),
      ],
    );
  }

  String _waveName(double w) {
    switch (w.round()) {
      case 0:
        return 'SINE';
      case 1:
        return 'SAW';
      case 2:
        return 'SQUARE';
      case 3:
        return 'TRIANGLE';
      default:
        return 'NOISE';
    }
  }
}
