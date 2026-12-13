// FALIZ STUDIO — reusable console widgets (panels, knobs, meters, buttons).
import 'dart:math' as math;

import 'package:flutter.material.dart';

import '../theme/faliz_theme.dart';

class FalizPanel extends StatelessWidget {
  const FalizPanel({
    super.key,
    required this.child,
    this.padding = const EdgeInsets.all(14),
    this.title,
    this.trailing,
    this.accent = FalizColors.purple,
    this.onTap,
  });

  final Widget child;
  final EdgeInsetsGeometry padding;
  final String? title;
  final Widget? trailing;
  final Color accent;
  final VoidCallback? onTap;

  @override
  Widget build(BuildContext context) {
    final body = Container(
      decoration: BoxDecoration(
        gradient: const LinearGradient(
          begin: Alignment.topLeft,
          end: Alignment.bottomRight,
          colors: [FalizColors.panelHi, FalizColors.panel],
        ),
        borderRadius: BorderRadius.circular(14),
        border: Border.all(color: accent.withValues(alpha: 0.28)),
        boxShadow: [
          BoxShadow(
            color: accent.withValues(alpha: 0.07),
            blurRadius: 18,
            offset: const Offset(0, 6),
          ),
        ],
      ),
      child: ClipRRect(
        borderRadius: BorderRadius.circular(13),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          mainAxisSize: MainAxisSize.min,
          children: [
            if (title != null)
              Container(
                padding:
                    const EdgeInsets.symmetric(horizontal: 14, vertical: 9),
                decoration: BoxDecoration(
                  color: accent.withValues(alpha: 0.08),
                  border: Border(
                    bottom: BorderSide(color: accent.withValues(alpha: 0.22)),
                  ),
                ),
                child: Row(
                  children: [
                    Container(
                      width: 3,
                      height: 12,
                      decoration: BoxDecoration(
                        color: accent,
                        borderRadius: BorderRadius.circular(2),
                        boxShadow: [
                          BoxShadow(
                            color: accent.withValues(alpha: 0.6),
                            blurRadius: 6,
                          ),
                        ],
                      ),
                    ),
                    const SizedBox(width: 8),
                    Expanded(
                      child: Text(
                        title!.toUpperCase(),
                        style: Theme.of(context)
                            .textTheme
                            .labelLarge
                            ?.copyWith(color: FalizColors.text),
                      ),
                    ),
                    if (trailing != null) trailing!,
                  ],
                ),
              ),
            Padding(padding: padding, child: child),
          ],
        ),
      ),
    );
    if (onTap == null) return body;
    return InkWell(
      borderRadius: BorderRadius.circular(14),
      onTap: onTap,
      child: body,
    );
  }
}

class NeonButton extends StatelessWidget {
  const NeonButton({
    super.key,
    required this.label,
    this.onPressed,
    this.icon,
    this.color = FalizColors.purple,
    this.filled = true,
    this.dense = false,
    this.busy = false,
  });

  final String label;
  final VoidCallback? onPressed;
  final IconData? icon;
  final Color color;
  final bool filled;
  final bool dense;
  final bool busy;

  @override
  Widget build(BuildContext context) {
    final enabled = onPressed != null;
    final c = enabled ? color : FalizColors.panelEdge;
    return Opacity(
      opacity: enabled ? 1 : 0.55,
      child: Material(
        color: filled ? c.withValues(alpha: 0.16) : Colors.transparent,
        borderRadius: BorderRadius.circular(10),
        child: InkWell(
          borderRadius: BorderRadius.circular(10),
          onTap: onPressed,
          child: Container(
            padding: EdgeInsets.symmetric(
              horizontal: dense ? 10 : 16,
              vertical: dense ? 7 : 12,
            ),
            decoration: BoxDecoration(
              borderRadius: BorderRadius.circular(10),
              border: Border.all(color: c.withValues(alpha: 0.65), width: 1.2),
              boxShadow: filled
                  ? [
                      BoxShadow(
                        color: c.withValues(alpha: 0.18),
                        blurRadius: 12,
                      ),
                    ]
                  : null,
            ),
            child: Row(
              mainAxisSize: MainAxisSize.min,
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                if (busy)
                  SizedBox(
                    width: 13,
                    height: 13,
                    child: CircularProgressIndicator(
                      strokeWidth: 2,
                      color: c,
                    ),
                  )
                else if (icon != null)
                  Icon(icon, size: dense ? 14 : 17, color: c),
                if (icon != null || busy) const SizedBox(width: 7),
                Text(
                  label,
                  style: TextStyle(
                    fontSize: dense ? 10 : 12,
                    fontWeight: FontWeight.w800,
                    letterSpacing: 1.2,
                    color: enabled ? FalizColors.text : FalizColors.muted,
                  ),
                ),
              ],
            ),
          ),
        ),
      ),
    );
  }
}

/// Rotary control rendered with a neon arc.
class FalizKnob extends StatelessWidget {
  const FalizKnob({
    super.key,
    required this.label,
    required this.value,
    required this.onChanged,
    this.min = 0,
    this.max = 1,
    this.color = FalizColors.cyan,
    this.display,
    this.size = 54,
    this.steps = 0,
  });

  final String label;
  final double value;
  final ValueChanged<double> onChanged;
  final double min;
  final double max;
  final Color color;
  final String? display;
  final double size;
  final int steps;

  void _drag(double dy, double dx) {
    final range = max - min;
    final delta = (-dy + dx) / 180.0 * range;
    var next = (value + delta).clamp(min, max);
    if (steps > 1) {
      final step = range / (steps - 1);
      next = (next / step).round() * step;
    }
    if (next != value) onChanged(next);
  }

  @override
  Widget build(BuildContext context) {
    final t = ((value - min) / (max - min)).clamp(0.0, 1.0);
    return GestureDetector(
      behavior: HitTestBehavior.opaque,
      onVerticalDragUpdate: (d) => _drag(d.delta.dy, 0),
      onHorizontalDragUpdate: (d) => _drag(0, d.delta.dx),
      onDoubleTap: () => onChanged((min + max) / 2),
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          SizedBox(
            width: size,
            height: size,
            child: CustomPaint(
              painter: _KnobPainter(t: t, color: color),
            ),
          ),
          const SizedBox(height: 3),
          Text(
            display ?? value.toStringAsFixed(2),
            style: TextStyle(
              fontSize: 9.5,
              fontWeight: FontWeight.w700,
              color: color,
              fontFeatures: const [FontFeature.tabularFigures()],
            ),
          ),
          const SizedBox(height: 1),
          Text(
            label.toUpperCase(),
            textAlign: TextAlign.center,
            maxLines: 1,
            overflow: TextOverflow.ellipsis,
            style: const TextStyle(
              fontSize: 8,
              fontWeight: FontWeight.w700,
              letterSpacing: 0.8,
              color: FalizColors.muted,
            ),
          ),
        ],
      ),
    );
  }
}

class _KnobPainter extends CustomPainter {
  _KnobPainter({required this.t, required this.color});

  final double t;
  final Color color;

  @override
  void paint(Canvas canvas, Size size) {
    final center = Offset(size.width / 2, size.height / 2);
    final radius = size.width / 2 - 4;
    const start = math.pi * 0.75;
    const sweep = math.pi * 1.5;
    final bg = Paint()
      ..style = PaintingStyle.stroke
      ..strokeWidth = 3.5
      ..strokeCap = StrokeCap.round
      ..color = FalizColors.panelEdge;
    canvas.drawArc(Rect.fromCircle(center: center, radius: radius), start,
        sweep, false, bg);
    final fg = Paint()
      ..style = PaintingStyle.stroke
      ..strokeWidth = 3.5
      ..strokeCap = StrokeCap.round
      ..shader = SweepGradient(
        startAngle: start,
        endAngle: start + sweep,
        colors: [color.withValues(alpha: 0.35), color],
        transform: const GradientRotation(0),
      ).createShader(Rect.fromCircle(center: center, radius: radius));
    canvas.drawArc(
        Rect.fromCircle(center: center, radius: radius), start, sweep * t, false, fg);
    final angle = start + sweep * t;
    final inner = radius - 8;
    final p1 = center + Offset(math.cos(angle), math.sin(angle)) * (inner - 7);
    final p2 = center + Offset(math.cos(angle), math.sin(angle)) * inner;
    canvas.drawLine(
      p1,
      p2,
      Paint()
        ..color = FalizColors.text
        ..strokeWidth = 2
        ..strokeCap = StrokeCap.round,
    );
    canvas.drawCircle(center, radius * 0.55,
        Paint()..color = FalizColors.bg.withValues(alpha: 0.75));
  }

  @override
  bool shouldRepaint(_KnobPainter old) => old.t != t || old.color != color;
}

/// Horizontal or vertical peak meter.
class LevelMeter extends StatelessWidget {
  const LevelMeter({
    super.key,
    required this.level,
    this.vertical = true,
    this.width = 8,
    this.height = 90,
    this.segments = 18,
  });

  final double level;
  final bool vertical;
  final double width;
  final double height;
  final int segments;

  Color _color(double t) {
    if (t > 0.92) return FalizColors.red;
    if (t > 0.72) return FalizColors.amber;
    return FalizColors.green;
  }

  @override
  Widget build(BuildContext context) {
    final lit = (level.clamp(0.0, 1.0) * segments).round();
    return SizedBox(
      width: vertical ? width : height,
      height: vertical ? height : width,
      child: CustomPaint(
        painter: _MeterPainter(
          lit: lit,
          segments: segments,
          vertical: vertical,
          colorFor: _color,
        ),
      ),
    );
  }
}

class _MeterPainter extends CustomPainter {
  _MeterPainter({
    required this.lit,
    required this.segments,
    required this.vertical,
    required this.colorFor,
  });

  final int lit;
  final int segments;
  final bool vertical;
  final Color Function(double) colorFor;

  @override
  void paint(Canvas canvas, Size size) {
    final gap = 2.0;
    final total = vertical ? size.height : size.width;
    final segLen = (total - gap * (segments - 1)) / segments;
    for (var i = 0; i < segments; i++) {
      final t = (i + 1) / segments;
      final on = i < lit;
      final color = on
          ? colorFor(t)
          : FalizColors.panelEdge.withValues(alpha: 0.55);
      final rect = vertical
          ? Rect.fromLTWH(0, total - (i + 1) * segLen - i * gap, size.width,
              segLen)
          : Rect.fromLTWH(i * (segLen + gap), 0, segLen, size.height);
      canvas.drawRRect(
        RRect.fromRectAndRadius(rect, const Radius.circular(1.4)),
        Paint()
          ..color = color
          ..maskFilter =
              on ? const MaskFilter.blur(BlurStyle.solid, 2) : null,
      );
    }
  }

  @override
  bool shouldRepaint(_MeterPainter old) =>
      old.lit != lit || old.vertical != vertical;
}

class SectionTitle extends StatelessWidget {
  const SectionTitle(this.text, {super.key, this.subtitle, this.trailing});

  final String text;
  final String? subtitle;
  final Widget? trailing;

  @override
  Widget build(BuildContext context) {
    return Row(
      crossAxisAlignment: CrossAxisAlignment.end,
      children: [
        Expanded(
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Text(
                text.toUpperCase(),
                style: Theme.of(context).textTheme.displayMedium?.copyWith(
                      fontSize: 19,
                      letterSpacing: 3.5,
                    ),
              ),
              if (subtitle != null) ...[
                const SizedBox(height: 3),
                Text(subtitle!,
                    style: Theme.of(context).textTheme.bodySmall),
              ],
            ],
          ),
        ),
        if (trailing != null) trailing!,
      ],
    );
  }
}

class FalizChip extends StatelessWidget {
  const FalizChip({
    super.key,
    required this.label,
    this.selected = false,
    this.onTap,
    this.color = FalizColors.purple,
    this.icon,
  });

  final String label;
  final bool selected;
  final VoidCallback? onTap;
  final Color color;
  final IconData? icon;

  @override
  Widget build(BuildContext context) {
    return GestureDetector(
      onTap: onTap,
      child: AnimatedContainer(
        duration: const Duration(milliseconds: 160),
        padding: const EdgeInsets.symmetric(horizontal: 10, vertical: 6),
        decoration: BoxDecoration(
          color: selected
              ? color.withValues(alpha: 0.18)
              : FalizColors.panel,
          borderRadius: BorderRadius.circular(8),
          border: Border.all(
            color: selected
                ? color.withValues(alpha: 0.8)
                : FalizColors.panelEdge,
          ),
        ),
        child: Row(
          mainAxisSize: MainAxisSize.min,
          children: [
            if (icon != null) ...[
              Icon(icon,
                  size: 12,
                  color: selected ? color : FalizColors.muted),
              const SizedBox(width: 5),
            ],
            Text(
              label,
              style: TextStyle(
                fontSize: 10.5,
                fontWeight: FontWeight.w700,
                letterSpacing: 0.4,
                color:
                    selected ? FalizColors.text : FalizColors.muted,
              ),
            ),
          ],
        ),
      ),
    );
  }
}

class StatusDot extends StatelessWidget {
  const StatusDot({super.key, required this.on, this.color});

  final bool on;
  final Color? color;

  @override
  Widget build(BuildContext context) {
    final c = on ? (color ?? FalizColors.green) : FalizColors.red;
    return Container(
      width: 8,
      height: 8,
      decoration: BoxDecoration(
        shape: BoxShape.circle,
        color: c,
        boxShadow: [BoxShadow(color: c.withValues(alpha: 0.8), blurRadius: 7)],
      ),
    );
  }
}

class MeterLabel extends StatelessWidget {
  const MeterLabel(this.text, {super.key, this.value, this.color});

  final String text;
  final String? value;
  final Color? color;

  @override
  Widget build(BuildContext context) {
    return Row(
      mainAxisAlignment: MainAxisAlignment.spaceBetween,
      children: [
        Text(text.toUpperCase(),
            style: const TextStyle(
              fontSize: 9,
              letterSpacing: 1.2,
              fontWeight: FontWeight.w700,
              color: FalizColors.muted,
            )),
        if (value != null)
          Text(value!,
              style: TextStyle(
                fontSize: 10,
                fontWeight: FontWeight.w700,
                color: color ?? FalizColors.cyan,
                fontFeatures: const [FontFeature.tabularFigures()],
              )),
      ],
    );
  }
}
