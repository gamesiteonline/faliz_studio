// FALIZ STUDIO — SAMPLES: built-in one-shot library, preview pads.
import 'package:flutter.material.dart';

import '../state/app_state.dart';
import '../theme/faliz_theme.dart';
import '../widgets/faliz_widgets.dart';

class SamplesScreen extends StatelessWidget {
  const SamplesScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final s = AppState.instance;
    final loaded = s.sampleIds.length;
    return SingleChildScrollView(
      padding: const EdgeInsets.fromLTRB(14, 14, 14, 24),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          SectionTitle(
            'Samples',
            subtitle: 'ORIGINAL 16-BIT ONE-SHOTS · GENERATED ON DEVICE',
            trailing: Text(
              '$loaded LOADED',
              style: const TextStyle(
                fontSize: 9,
                letterSpacing: 1.3,
                color: FalizColors.green,
              ),
            ),
          ),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Drum pad preview',
            accent: FalizColors.cyan,
            child: Column(
              children: [
                GridView.count(
                  crossAxisCount: 4,
                  shrinkWrap: true,
                  physics: const NeverScrollableScrollPhysics(),
                  mainAxisSpacing: 7,
                  crossAxisSpacing: 7,
                  childAspectRatio: 1.35,
                  children: [
                    for (var i = 0; i < s.sampleAssets.length; i++)
                      _Pad(
                        index: i,
                        name: s.sampleAssets[i].name,
                        loaded: s.sampleIds.containsKey(s.sampleAssets[i].name),
                        onTap: () => s.previewSample(i),
                      ),
                  ],
                ),
                const SizedBox(height: 8),
                const Text(
                  'Pads trigger the selected drum track. Add a drum track in Studio if previews are silent.',
                  textAlign: TextAlign.center,
                  style: TextStyle(
                    fontSize: 9,
                    height: 1.4,
                    color: FalizColors.muted,
                  ),
                ),
              ],
            ),
          ),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Library',
            child: Column(
              children: [
                for (final a in s.sampleAssets)
                  Padding(
                    padding: const EdgeInsets.only(bottom: 6),
                    child: Row(
                      children: [
                        const Icon(Icons.graphic_eq_rounded,
                            size: 13, color: FalizColors.purple),
                        const SizedBox(width: 8),
                        Expanded(
                          child: Text(
                            a.name,
                            style: const TextStyle(
                              fontSize: 11,
                              color: FalizColors.text,
                            ),
                          ),
                        ),
                        Text(
                          s.sampleIds.containsKey(a.name)
                              ? 'ID ${s.sampleIds[a.name]}'
                              : 'ERROR',
                          style: TextStyle(
                            fontSize: 8.5,
                            letterSpacing: 1,
                            fontWeight: FontWeight.w700,
                            color: s.sampleIds.containsKey(a.name)
                                ? FalizColors.muted
                                : FalizColors.red,
                          ),
                        ),
                      ],
                    ),
                  ),
              ],
            ),
          ),
          const SizedBox(height: 12),
          FalizPanel(
            title: 'Folder',
            accent: FalizColors.amber,
            child: SelectableText(
              '${s.filesDir}/Samples',
              style: const TextStyle(
                fontSize: 10,
                height: 1.5,
                color: FalizColors.muted,
                fontFamily: 'monospace',
              ),
            ),
          ),
        ],
      ),
    );
  }
}

class _Pad extends StatelessWidget {
  const _Pad({
    required this.index,
    required this.name,
    required this.loaded,
    required this.onTap,
  });

  final int index;
  final String name;
  final bool loaded;
  final VoidCallback onTap;

  @override
  Widget build(BuildContext context) {
    final color = FalizColors.trackPalette[index % FalizColors.trackPalette.length];
    return GestureDetector(
      onTap: loaded ? onTap : null,
      child: Container(
        decoration: BoxDecoration(
          gradient: LinearGradient(
            begin: Alignment.topLeft,
            end: Alignment.bottomRight,
            colors: [
              color.withValues(alpha: 0.22),
              FalizColors.panel,
            ],
          ),
          borderRadius: BorderRadius.circular(9),
          border: Border.all(color: color.withValues(alpha: 0.5)),
        ),
        child: Column(
          mainAxisAlignment: MainAxisAlignment.center,
          children: [
            Text(
              '${index + 1}'.padLeft(2, '0'),
              style: TextStyle(
                fontSize: 8,
                letterSpacing: 1.2,
                fontWeight: FontWeight.w800,
                color: color.withValues(alpha: 0.8),
              ),
            ),
            const SizedBox(height: 2),
            Padding(
              padding: const EdgeInsets.symmetric(horizontal: 3),
              child: Text(
                name.toUpperCase(),
                textAlign: TextAlign.center,
                maxLines: 2,
                overflow: TextOverflow.ellipsis,
                style: const TextStyle(
                  fontSize: 7.5,
                  fontWeight: FontWeight.w800,
                  letterSpacing: 0.4,
                  height: 1.2,
                  color: FalizColors.text,
                ),
              ),
            ),
          ],
        ),
      ),
    );
  }
}
