// FALIZ STUDIO — visual identity: dark FL-style console with electric
// purple and cyan accents. Original design by Fahad Mohamed / GameSiteOnline.
import 'package:flutter.material.dart';

class FalizColors {
  static const bg = Color(0xFF07050C);
  static const bg2 = Color(0xFF0C0814);
  static const panel = Color(0xFF130E1F);
  static const panelHi = Color(0xFF1B1329);
  static const panelEdge = Color(0xFF2A1D40);
  static const purple = Color(0xFFB24BFF);
  static const purpleDeep = Color(0xFF7A1FD1);
  static const cyan = Color(0xFF24E4FF);
  static const pink = Color(0xFFFF4BD8);
  static const green = Color(0xFF3DFFB4);
  static const amber = Color(0xFFFFC94D);
  static const red = Color(0xFFFF4D6D);
  static const text = Color(0xFFF3EDFF);
  static const muted = Color(0xFF9A8FB5);
  static const gridLine = Color(0xFF241836);

  static const trackPalette = <Color>[
    purple,
    cyan,
    pink,
    green,
    amber,
    Color(0xFF6E8BFF),
    Color(0xFFFF8A4D),
    Color(0xFF9D7BFF),
  ];
}

class FalizTheme {
  static ThemeData build() {
    final scheme = ColorScheme.fromSeed(
      seedColor: FalizColors.purple,
      brightness: Brightness.dark,
      primary: FalizColors.purple,
      secondary: FalizColors.cyan,
      surface: FalizColors.panel,
      error: FalizColors.red,
    );
    return ThemeData(
      useMaterial3: true,
      colorScheme: scheme,
      scaffoldBackgroundColor: FalizColors.bg,
      canvasColor: FalizColors.bg,
      dividerColor: FalizColors.gridLine,
      splashFactory: InkSparkle.splashFactory,
      textTheme: const TextTheme(
        displayLarge: TextStyle(
          fontSize: 34,
          fontWeight: FontWeight.w900,
          letterSpacing: 6,
          color: FalizColors.text,
        ),
        displayMedium: TextStyle(
          fontSize: 24,
          fontWeight: FontWeight.w800,
          letterSpacing: 2,
          color: FalizColors.text,
        ),
        titleLarge: TextStyle(
          fontSize: 18,
          fontWeight: FontWeight.w700,
          letterSpacing: 1.2,
          color: FalizColors.text,
        ),
        titleMedium: TextStyle(
          fontSize: 14,
          fontWeight: FontWeight.w700,
          letterSpacing: 0.8,
          color: FalizColors.text,
        ),
        bodyMedium: TextStyle(fontSize: 13, color: FalizColors.text),
        bodySmall: TextStyle(fontSize: 11, color: FalizColors.muted),
        labelLarge: TextStyle(
          fontSize: 12,
          fontWeight: FontWeight.w700,
          letterSpacing: 1.4,
          color: FalizColors.text,
        ),
        labelSmall: TextStyle(
          fontSize: 9,
          fontWeight: FontWeight.w600,
          letterSpacing: 1.6,
          color: FalizColors.muted,
        ),
      ),
      sliderTheme: SliderThemeData(
        activeTrackColor: FalizColors.purple,
        inactiveTrackColor: FalizColors.panelEdge,
        thumbColor: FalizColors.cyan,
        overlayColor: FalizColors.cyan.withValues(alpha: 0.12),
        trackHeight: 3,
      ),
      switchTheme: SwitchThemeData(
        thumbColor: WidgetStateProperty.resolveWith(
          (states) => states.contains(WidgetState.selected)
              ? FalizColors.cyan
              : FalizColors.muted,
        ),
        trackColor: WidgetStateProperty.resolveWith(
          (states) => states.contains(WidgetState.selected)
              ? FalizColors.purple.withValues(alpha: 0.55)
              : FalizColors.panelEdge,
        ),
      ),
      scrollbarTheme: ScrollbarThemeData(
        thumbColor: WidgetStateProperty.all(FalizColors.panelEdge),
      ),
    );
  }
}
