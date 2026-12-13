// FALIZ STUDIO — STUDIO: arrangement lanes, step sequencer, live keyboard.
import 'package:flutter.material.dart';

import '../state/app_state.dart';
import '../theme/faliz_theme.dart';
import '../widgets/faliz_widgets.dart';

class StudioScreen extends StatefulWidget {
  const StudioScreen({super.key});

  @override
  State<StudioScreen> createState() => _StudioScreenState();
}

class _StudioScreenState extends State<StudioScreen> {
  final AppState s = AppState.instance;

  // Demo pattern mirrors AppState.buildDemoProject().
  final Map<int, Set<int>> _steps = {
    0: {0, 4, 8, 12},
    1: {4, 12},
    2: {0, 2, 4, 6, 8, 10, 12},
    4: {14},
  };

  static const _pads = <(int, String, Color)>[
    (0, 'KICK', FalizColors.purple),
    (1, 'SNARE', FalizColors.cyan),
    (2, 'HAT', FalizColors.green),
    (4, 'OPEN', FalizColors.amber),
  ];

  @override
  Widget build(BuildContext context) {
    final selected = s.selectedTrack;
    final drum = s.tracks.where((t) => t.type == 2).toList();
    final drumTrack = drum.isEmpty ? null : drum.first;
    return SingleChildScrollView(
      padding: const EdgeInsets.fromLTRB(14, 14, 14, 24),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          const SectionTitle('Studio', subtitle: 'ARRANGE · PROGRAM · PLAY'),
          const SizedBox(height: 14),
          FalizPanel(
            title: 'Arrange',
            trailing: Text(
              '${s.tracks.length} TRACKS',
              style: const TextStyle(
                fontSize: 8.5,
                letterSpacing: 1.2,
                color: FalizColors.muted,
              ),
            ),
            child: Column(
              children: [
                for (final t in s.tracks) _lane(t),
                const SizedBox(height: 6),
                Row(
                  children: [
                    Expanded(
                      child: NeonButton(
                        label: 'SYNTH',
                        icon: Icons.piano_rounded,
                        dense: true,
                        filled: false,
                        onPressed: () {
                          s.addTrack(1);
                          setState(() {});
                        },
                      ),
                    ),
                    const SizedBox(width: 7),
                    Expanded(
                      child: NeonButton(
                        label: 'DRUMS',
                        icon: Icons.grid_view_rounded,
                        dense: true,
                        color: FalizColors.green,
                        filled: false,
                        onPressed: () {
                          s.addTrack(2);
                          setState(() {});
                        },
                      ),
                    ),
                    const SizedBox(width: 7),
                    Expanded(
                      child: NeonButton(
                        label: 'AUDIO',
                        icon: Icons.mic_rounded,
                        dense: true,
                        color: FalizColors.amber,
                        filled: false,
                        onPressed: () {
                          s.addTrack(0);
                          setState(() {});
                        },
                      ),
                    ),
                  ],
                ),
              ],
            ),
          ),
          const SizedBox(height: 14),
          FalizPanel(
            title: 'Step sequencer',
            accent: FalizColors.green,
            trailing: Text(
              drumTrack?.name.toUpperCase() ?? 'NO DRUM TRACK',
              style: const TextStyle(
                fontSize: 8.5,
                letterSpacing: 1.2,
                color: FalizColors.muted,
              ),
            ),
            child: drumTrack == null
                ? const Text(
                    'Add a drum track to program a pattern.',
                    style: TextStyle(fontSize: 11, color: FalizColors.muted),
                  )
                : Column(
                    children: [
                      for (final pad in _pads) _stepRow(drumTrack.id, pad),
                      const SizedBox(height: 8),
                      Row(
                        mainAxisAlignment: MainAxisAlignment.spaceBetween,
                        children: [
                          const Text(
                            'TAP A STEP TO TOGGLE',
                            style: TextStyle(
                              fontSize: 8,
                              letterSpacing: 1.4,
                              color: FalizColors.muted,
                            ),
                          ),
                          Text(
                            '16 STEPS · 1 BAR',
                            style: TextStyle(
                              fontSize: 8,
                              letterSpacing: 1.4,
                              color: FalizColors.green.withValues(alpha: 0.8),
                            ),
                          ),
                        ],
                      ),
                    ],
                  ),
          ),
          const SizedBox(height: 14),
          FalizPanel(
            title: 'Keyboard',
            accent: FalizColors.cyan,
            trailing: Text(
              selected == null
                  ? 'NO TRACK'
                  : '${selected.name.toUpperCase()} · ${selected.typeLabel}',
              style: const TextStyle(
                fontSize: 8.5,
                letterSpacing: 1.2,
                color: FalizColors.muted,
              ),
            ),
            child: Column(
              children: [
                _Keyboard(trackId: selected?.id),
                const SizedBox(height: 8),
                Row(
                  children: [
                    Expanded(
                      child: NeonButton(
                        label: 'HOLD A NOTE',
                        icon: Icons.touch_app_rounded,
                        dense: true,
                        color: FalizColors.cyan,
                        filled: false,
                        onPressed: selected == null
                            ? null
                            : () => s.testTone(),
                      ),
                    ),
                    const SizedBox(width: 8),
                    Expanded(
                      child: NeonButton(
                        label: 'ALL NOTES OFF',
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
        ],
      ),
    );
  }

  Widget _lane(TrackInfo t) {
    final active = t.id == s.selectedTrackId;
    return GestureDetector(
      onTap: () => setState(() => s.selectTrack(t.id)),
      child: Container(
        margin: const EdgeInsets.only(bottom: 8),
        padding: const EdgeInsets.all(8),
        decoration: BoxDecoration(
          color: active
              ? t.color.withValues(alpha: 0.08)
              : FalizColors.bg.withValues(alpha: 0.4),
          borderRadius: BorderRadius.circular(9),
          border: Border.all(
            color: active
                ? t.color.withValues(alpha: 0.55)
                : FalizColors.gridLine,
          ),
        ),
        child: Row(
          children: [
            Container(
              width: 4,
              height: 34,
              decoration: BoxDecoration(
                color: t.color,
                borderRadius: BorderRadius.circular(2),
                boxShadow: [
                  BoxShadow(color: t.color.withValues(alpha: 0.5), blurRadius: 6),
                ],
              ),
            ),
            const SizedBox(width: 8),
            SizedBox(
              width: 88,
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(
                    t.name,
                    maxLines: 1,
                    overflow: TextOverflow.ellipsis,
                    style: const TextStyle(
                      fontSize: 11,
                      fontWeight: FontWeight.w700,
                      color: FalizColors.text,
                    ),
                  ),
                  Text(
                    t.typeLabel,
                    style: const TextStyle(
                      fontSize: 7.5,
                      letterSpacing: 1.2,
                      color: FalizColors.muted,
                    ),
                  ),
                ],
              ),
            ),
            Expanded(
              child: SizedBox(
                height: 34,
                child: LayoutBuilder(
                  builder: (context, box) {
                    final cell = box.maxWidth / 8;
                    return Stack(
                      children: [
                        for (var bar = 0; bar < 8; bar++)
                          Positioned(
                            left: bar * cell,
                            top: 0,
                            width: cell - 3,
                            height: 34,
                            child: Container(
                              decoration: BoxDecoration(
                                color: t.color.withValues(
                                    alpha: t.type == 2 ? 0.16 : 0.3),
                                borderRadius: BorderRadius.circular(4),
                                border: Border.all(
                                  color: t.color.withValues(alpha: 0.5),
                                ),
                              ),
                              child: bar == 0
                                  ? Center(
                                      child: Text(
                                        t.type == 2 ? '● ● ● ●' : 'CLIP',
                                        style: TextStyle(
                                          fontSize: 7,
                                          letterSpacing: 0.8,
                                          fontWeight: FontWeight.w800,
                                          color: t.color,
                                        ),
                                      ),
                                    )
                                  : null,
                            ),
                          ),
                      ],
                    );
                  },
                ),
              ),
            ),
            const SizedBox(width: 8),
            GestureDetector(
              onTap: () => setState(() => s.toggleMute(t.id)),
              child: _MiniToggle(label: 'M', on: t.mute, color: FalizColors.red),
            ),
            const SizedBox(width: 4),
            GestureDetector(
              onTap: () => setState(() => s.toggleSolo(t.id)),
              child:
                  _MiniToggle(label: 'S', on: t.solo, color: FalizColors.amber),
            ),
          ],
        ),
      ),
    );
  }

  Widget _stepRow(int trackId, (int, String, Color) pad) {
    final (padIndex, label, color) = pad;
    final steps = _steps[padIndex] ?? <int>{};
    return Padding(
      padding: const EdgeInsets.only(bottom: 5),
      child: Row(
        children: [
          SizedBox(
            width: 46,
            child: Text(
              label,
              style: TextStyle(
                fontSize: 8.5,
                fontWeight: FontWeight.w800,
                letterSpacing: 1.1,
                color: color,
              ),
            ),
          ),
          for (var i = 0; i < 16; i++)
            Expanded(
              child: GestureDetector(
                onTap: () {
                  setState(() {
                    final set = _steps.putIfAbsent(padIndex, () => <int>{});
                    final on = !set.contains(i);
                    if (on) {
                      set.add(i);
                    } else {
                      set.remove(i);
                    }
                    s.setStep(trackId, i, padIndex, on);
                  });
                },
                child: Container(
                  height: 26,
                  margin: const EdgeInsets.symmetric(horizontal: 1.5),
                  decoration: BoxDecoration(
                    color: steps.contains(i)
                        ? color.withValues(alpha: 0.85)
                        : (i % 4 == 0
                            ? FalizColors.panelEdge.withValues(alpha: 0.7)
                            : FalizColors.bg),
                    borderRadius: BorderRadius.circular(4),
                    border: Border.all(
                      color: steps.contains(i)
                          ? color
                          : FalizColors.gridLine,
                    ),
                    boxShadow: steps.contains(i)
                        ? [
                            BoxShadow(
                              color: color.withValues(alpha: 0.5),
                              blurRadius: 8,
                            ),
                          ]
                        : null,
                  ),
                ),
              ),
            ),
        ],
      ),
    );
  }
}

class _MiniToggle extends StatelessWidget {
  const _MiniToggle({
    required this.label,
    required this.on,
    required this.color,
  });

  final String label;
  final bool on;
  final Color color;

  @override
  Widget build(BuildContext context) {
    return Container(
      width: 20,
      height: 20,
      alignment: Alignment.center,
      decoration: BoxDecoration(
        color: on ? color.withValues(alpha: 0.25) : FalizColors.panel,
        borderRadius: BorderRadius.circular(4),
        border: Border.all(
          color: on ? color : FalizColors.panelEdge,
        ),
      ),
      child: Text(
        label,
        style: TextStyle(
          fontSize: 8.5,
          fontWeight: FontWeight.w900,
          color: on ? color : FalizColors.muted,
        ),
      ),
    );
  }
}

class _Keyboard extends StatefulWidget {
  const _Keyboard({this.trackId});

  final int? trackId;

  @override
  State<_Keyboard> createState() => _KeyboardState();
}

class _KeyboardState extends State<_Keyboard> {
  final AppState s = AppState.instance;
  final Set<int> _held = {};

  static const _black = {1, 3, 6, 8, 10};

  @override
  Widget build(BuildContext context) {
    final enabled = widget.trackId != null;
    return SizedBox(
      height: 92,
      child: Row(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          for (var octave = 0; octave < 2; octave++)
            for (var note = 0; note < 12; note++)
              Expanded(
                child: _whiteKey(60 + octave * 12 + note, !_black.contains(note),
                    enabled),
              ),
        ],
      ),
    );
  }

  Widget _whiteKey(int semitone, bool isWhite, bool enabled) {
    final held = _held.contains(semitone);
    return GestureDetector(
      behavior: HitTestBehavior.opaque,
      onTapDown: enabled ? (_) => _down(semitone) : null,
      onTapUp: enabled ? (_) => _up(semitone) : null,
      onTapCancel: enabled ? () => _up(semitone) : null,
      child: Container(
        margin: const EdgeInsets.symmetric(horizontal: 0.7),
        decoration: BoxDecoration(
          gradient: LinearGradient(
            begin: Alignment.topCenter,
            end: Alignment.bottomCenter,
            colors: held
                ? [FalizColors.cyan, FalizColors.purple]
                : isWhite
                    ? [FalizColors.text, const Color(0xFFBFB6D6)]
                    : [const Color(0xFF1A1228), const Color(0xFF0B0712)],
          ),
          borderRadius: const BorderRadius.vertical(
            bottom: Radius.circular(4),
          ),
          border: Border.all(
            color: isWhite
                ? FalizColors.muted.withValues(alpha: 0.3)
                : FalizColors.purpleDeep,
          ),
          boxShadow: held
              ? [
                  BoxShadow(
                    color: FalizColors.cyan.withValues(alpha: 0.6),
                    blurRadius: 10,
                  ),
                ]
              : null,
        ),
        child: isWhite
            ? Align(
                alignment: Alignment.bottomCenter,
                child: Padding(
                  padding: const EdgeInsets.only(bottom: 4),
                  child: Text(
                    _noteName(semitone),
                    style: const TextStyle(
                      fontSize: 7,
                      fontWeight: FontWeight.w800,
                      color: FalizColors.bg,
                    ),
                  ),
                ),
              )
            : null,
      ),
    );
  }

  String _noteName(int midi) {
    const names = [
      'C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'
    ];
    return '${names[midi % 12]}${midi ~/ 12 - 1}';
  }

  void _down(int semitone) {
    if (widget.trackId == null) return;
    setState(() => _held.add(semitone));
    s.noteOn(widget.trackId!, semitone, 0.85);
  }

  void _up(int semitone) {
    if (widget.trackId == null) return;
    setState(() => _held.remove(semitone));
    s.noteOff(widget.trackId!, semitone);
  }
}
