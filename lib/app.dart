// FALIZ STUDIO — application shell.
import 'package:flutter.material.dart';

import 'screens/effects_screen.dart';
import 'screens/home_screen.dart';
import 'screens/instruments_screen.dart';
import 'screens/mastering_screen.dart';
import 'screens/mixer_screen.dart';
import 'screens/samples_screen.dart';
import 'screens/settings_screen.dart';
import 'screens/studio_screen.dart';
import 'state/app_state.dart';
import 'theme/faliz_theme.dart';
import 'widgets/faliz_widgets.dart';

class FalizApp extends StatefulWidget {
  const FalizApp({super.key});

  @override
  State<FalizApp> createState() => _FalizAppState();
}

class _FalizAppState extends State<FalizApp> {
  final AppState state = AppState.instance;
  int _tab = 0;

  static const _tabs = <(String, IconData)>[
    ('Home', Icons.grid_view_rounded),
    ('Studio', Icons.timeline_rounded),
    ('Instruments', Icons.piano_rounded),
    ('Samples', Icons.graphic_eq_rounded),
    ('Effects', Icons.auto_awesome_rounded),
    ('Mixer', Icons.tune_rounded),
    ('Mastering', Icons.multitrack_audio_rounded),
    ('Settings', Icons.settings_rounded),
  ];

  static const _screens = <Widget>[
    HomeScreen(),
    StudioScreen(),
    InstrumentsScreen(),
    SamplesScreen(),
    EffectsScreen(),
    MixerScreen(),
    MasteringScreen(),
    SettingsScreen(),
  ];

  @override
  void initState() {
    super.initState();
    state.init();
  }

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'FALIZ STUDIO',
      debugShowCheckedModeBanner: false,
      theme: FalizTheme.build(),
      home: AnimatedBuilder(
        animation: state,
        builder: (context, _) {
          return Scaffold(
            body: Container(
              decoration: const BoxDecoration(
                gradient: RadialGradient(
                  center: Alignment(-0.75, -0.9),
                  radius: 1.45,
                  colors: [
                    Color(0xFF1B0A2E),
                    FalizColors.bg,
                    Color(0xFF05030A),
                  ],
                  stops: [0.0, 0.55, 1.0],
                ),
              ),
              child: SafeArea(
                child: Column(
                  children: [
                    _Header(state: state),
                    _NavStrip(
                      index: _tab,
                      tabs: _tabs,
                      onSelect: (i) => setState(() => _tab = i),
                    ),
                    Expanded(
                      child: IndexedStack(index: _tab, children: _screens),
                    ),
                    _TransportBar(state: state),
                  ],
                ),
              ),
            ),
          );
        },
      ),
    );
  }
}

class _Header extends StatelessWidget {
  const _Header({required this.state});

  final AppState state;

  @override
  Widget build(BuildContext context) {
    return Container(
      height: 62,
      padding: const EdgeInsets.symmetric(horizontal: 14),
      decoration: const BoxDecoration(
        border: Border(
          bottom: BorderSide(color: FalizColors.gridLine),
        ),
      ),
      child: Row(
        children: [
          ShaderMask(
            shaderCallback: (rect) => const LinearGradient(
              colors: [FalizColors.cyan, FalizColors.purple, FalizColors.pink],
            ).createShader(rect),
            child: const Text(
              'FALIZ',
              style: TextStyle(
                fontSize: 21,
                fontWeight: FontWeight.w900,
                letterSpacing: 4,
                color: Colors.white,
              ),
            ),
          ),
          const SizedBox(width: 6),
          const Padding(
            padding: EdgeInsets.only(top: 3),
            child: Text(
              'STUDIO',
              style: TextStyle(
                fontSize: 10,
                fontWeight: FontWeight.w700,
                letterSpacing: 3.5,
                color: FalizColors.muted,
              ),
            ),
          ),
          const Spacer(),
          Container(
            padding: const EdgeInsets.symmetric(horizontal: 9, vertical: 6),
            decoration: BoxDecoration(
              color: FalizColors.panel,
              borderRadius: BorderRadius.circular(20),
              border: Border.all(color: FalizColors.panelEdge),
            ),
            child: Row(
              mainAxisSize: MainAxisSize.min,
              children: [
                StatusDot(
                  on: state.audioRunning,
                  color: state.audioRunning ? FalizColors.green : FalizColors.red,
                ),
                const SizedBox(width: 6),
                Text(
                  state.audioRunning ? 'ENGINE LIVE' : 'ENGINE IDLE',
                  style: const TextStyle(
                    fontSize: 8.5,
                    fontWeight: FontWeight.w800,
                    letterSpacing: 1.3,
                    color: FalizColors.muted,
                  ),
                ),
              ],
            ),
          ),
          const SizedBox(width: 8),
          SizedBox(
            width: 46,
            child: Column(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                MeterLabel('MASTER', value: '${state.peakL > state.peakR ? (state.peakL * 100).round() : (state.peakR * 100).round()}'),
                const SizedBox(height: 3),
                LevelMeter(
                  level: state.peakL > state.peakR ? state.peakL : state.peakR,
                  vertical: false,
                  width: 4,
                  height: 46,
                  segments: 12,
                ),
              ],
            ),
          ),
        ],
      ),
    );
  }
}

class _NavStrip extends StatelessWidget {
  const _NavStrip({
    required this.index,
    required this.tabs,
    required this.onSelect,
  });

  final int index;
  final List<(String, IconData)> tabs;
  final ValueChanged<int> onSelect;

  IconData _iconFor(String label) {
    for (final t in tabs) {
      if (t.$1 == label) return t.$2;
    }
    return Icons.circle;
  }

  @override
  Widget build(BuildContext context) {
    return SizedBox(
      height: 56,
      child: ListView.separated(
        scrollDirection: Axis.horizontal,
        padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 9),
        itemCount: tabs.length,
        separatorBuilder: (_, _) => const SizedBox(width: 7),
        itemBuilder: (context, i) {
          final selected = i == index;
          final (label, _) = tabs[i];
          return GestureDetector(
            onTap: () => onSelect(i),
            child: AnimatedContainer(
              duration: const Duration(milliseconds: 180),
              padding: const EdgeInsets.symmetric(horizontal: 11),
              decoration: BoxDecoration(
                borderRadius: BorderRadius.circular(9),
                gradient: selected
                    ? LinearGradient(colors: [
                        FalizColors.purple.withValues(alpha: 0.3),
                        FalizColors.cyan.withValues(alpha: 0.14),
                      ])
                    : null,
                color: selected ? null : FalizColors.panel,
                border: Border.all(
                  color: selected
                      ? FalizColors.purple.withValues(alpha: 0.8)
                      : FalizColors.panelEdge,
                ),
                boxShadow: selected
                    ? [
                        BoxShadow(
                          color: FalizColors.purple.withValues(alpha: 0.25),
                          blurRadius: 12,
                        ),
                      ]
                    : null,
              ),
              child: Row(
                children: [
                  Icon(
                    _iconFor(label),
                    size: 14,
                    color: selected ? FalizColors.cyan : FalizColors.muted,
                  ),
                  const SizedBox(width: 6),
                  Text(
                    label.toUpperCase(),
                    style: TextStyle(
                      fontSize: 9.5,
                      fontWeight: FontWeight.w800,
                      letterSpacing: 1.1,
                      color:
                          selected ? FalizColors.text : FalizColors.muted,
                    ),
                  ),
                ],
              ),
            ),
          );
        },
      ),
    );
  }
}

class _TransportBar extends StatelessWidget {
  const _TransportBar({required this.state});

  final AppState state;

  String get _position {
    final bar = (state.positionBeats / 4).floor() + 1;
    final beat = (state.positionBeats % 4) + 1;
    return 'BAR $bar.$beat';
  }

  @override
  Widget build(BuildContext context) {
    return Container(
      height: 68,
      padding: const EdgeInsets.symmetric(horizontal: 12),
      decoration: BoxDecoration(
        color: FalizColors.bg2,
        border: const Border(top: BorderSide(color: FalizColors.gridLine)),
        boxShadow: [
          BoxShadow(
            color: FalizColors.purple.withValues(alpha: 0.08),
            blurRadius: 20,
            offset: const Offset(0, -6),
          ),
        ],
      ),
      child: Row(
        children: [
          _RoundTransport(
            icon: state.playing ? Icons.pause_rounded : Icons.play_arrow_rounded,
            color: state.playing ? FalizColors.cyan : FalizColors.purple,
            onTap: state.toggleTransport,
          ),
          const SizedBox(width: 8),
          _RoundTransport(
            icon: Icons.stop_rounded,
            color: FalizColors.red,
            onTap: state.stop,
          ),
          const SizedBox(width: 12),
          Expanded(
            child: Column(
              mainAxisAlignment: MainAxisAlignment.center,
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(
                  _position,
                  style: const TextStyle(
                    fontSize: 15,
                    fontWeight: FontWeight.w900,
                    letterSpacing: 2,
                    color: FalizColors.text,
                    fontFeatures: [FontFeature.tabularFigures()],
                  ),
                ),
                Text(
                  '${state.positionBeats.toStringAsFixed(2)} BEATS · ${state.tracks.length} TRACKS',
                  style: const TextStyle(
                    fontSize: 8,
                    letterSpacing: 1.1,
                    color: FalizColors.muted,
                  ),
                ),
              ],
            ),
          ),
          Column(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              const Text(
                'TEMPO',
                style: TextStyle(
                  fontSize: 7.5,
                  letterSpacing: 1.6,
                  color: FalizColors.muted,
                ),
              ),
              Row(
                children: [
                  _SmallStep(
                    icon: Icons.remove,
                    onTap: () => state.setTempo(state.bpm - 1),
                  ),
                  Container(
                    width: 56,
                    alignment: Alignment.center,
                    child: Text(
                      state.bpm.toStringAsFixed(0),
                      style: const TextStyle(
                        fontSize: 17,
                        fontWeight: FontWeight.w900,
                        color: FalizColors.cyan,
                        fontFeatures: [FontFeature.tabularFigures()],
                      ),
                    ),
                  ),
                  _SmallStep(
                    icon: Icons.add,
                    onTap: () => state.setTempo(state.bpm + 1),
                  ),
                ],
              ),
            ],
          ),
        ],
      ),
    );
  }
}

class _RoundTransport extends StatelessWidget {
  const _RoundTransport({
    required this.icon,
    required this.color,
    required this.onTap,
  });

  final IconData icon;
  final Color color;
  final VoidCallback onTap;

  @override
  Widget build(BuildContext context) {
    return GestureDetector(
      onTap: onTap,
      child: Container(
        width: 42,
        height: 42,
        decoration: BoxDecoration(
          shape: BoxShape.circle,
          color: color.withValues(alpha: 0.16),
          border: Border.all(color: color.withValues(alpha: 0.85), width: 1.4),
          boxShadow: [
            BoxShadow(color: color.withValues(alpha: 0.35), blurRadius: 14),
          ],
        ),
        child: Icon(icon, color: color, size: 24),
      ),
    );
  }
}

class _SmallStep extends StatelessWidget {
  const _SmallStep({required this.icon, required this.onTap});

  final IconData icon;
  final VoidCallback onTap;

  @override
  Widget build(BuildContext context) {
    return GestureDetector(
      onTap: onTap,
      child: Container(
        width: 22,
        height: 22,
        decoration: BoxDecoration(
          color: FalizColors.panel,
          borderRadius: BorderRadius.circular(5),
          border: Border.all(color: FalizColors.panelEdge),
        ),
        child: Icon(icon, size: 13, color: FalizColors.muted),
      ),
    );
  }
}
