#pragma once
struct Point {
  int x, y;
};
using Stroke = vector<Point>;
static double distanceOf(Point a, Point b) {
  return hypot(a.x - b.x, a.y - b.y);
}
static double lengthOf(const Stroke &s) {
  double length = 0;
  for (size_t i = 1; i < s.size(); ++i)
    length += distanceOf(s[i - 1], s[i]);
  return length;
}
static Point along(const Stroke &s, double length) {
  for (size_t i = 1; i < s.size(); i++) {
    auto a = s[i - 1], b = s[i];
    double d = distanceOf(a, b);
    if (d > 0 && length <= d)
      return {int(a.x + (b.x - a.x) * length / d),
              int(a.y + (b.y - a.y) * length / d)};
    length -= d;
  }
  return s.back();
}
// Compare equally spaced arc-length samples; writing speed is irrelevant.
static string checkStroke(const Stroke &ref, const Stroke &pen) {
  if (pen.size() < 2)
    return "Draw from the dot";
  double a = lengthOf(ref), b = lengthOf(pen);
  if (distanceOf(ref.front(), pen.front()) > min(155., a * .43 + 45))
    return "Start at the dot";
  if (b < a * .48 ||
      distanceOf(ref.back(), pen.back()) > min(165., a * .48 + 45))
    return "Follow to the end";
  if (b > a * 2.0 + 50)
    return "Try a smoother line";
  double sum = 0;
  for (int i = 0; i <= 20; i++)
    sum += distanceOf(along(ref, a * i / 20), along(pen, b * i / 20));
  return sum / 21 > min(117., a * .22 + 48) ? "Follow the guide" : "";
}
static void segment(Canvas &c, Point a, Point b, int radius, uint32_t color) {
  int count = max(1, int(distanceOf(a, b) / max(1, radius / 2)));
  for (int i = 0; i <= count; i++) {
    int x = a.x + (b.x - a.x) * i / count, y = a.y + (b.y - a.y) * i / count;
    c.fillRound(c.U(x - radius), c.U(y - radius), c.U(2 * radius),
                c.U(2 * radius), c.U(radius), color);
  }
}
struct Writing {
  static constexpr int left = 23, top = 70, side = 372;
  vector<Stroke> ink;
  Stroke pen;
  string status = "Start at the dot";
  int character = 0;
  bool guide = true;
  long long animation = 0;
  void reset() {
    ink.clear();
    pen.clear();
    animation = 0;
    status = "Start at the dot";
  }
  bool point(int x, int y) {
    if (x < left || x > left + side || y < top || y > top + side || animation)
      return false;
    Point p{(x - left) * 1024 / side, (y - top) * 1024 / side};
    if (pen.empty() || distanceOf(pen.back(), p) > 5)
      pen.push_back(p);
    return true;
  }
  void finish(const vector<Stroke> &strokes) {
    if (ink.size() < strokes.size()) {
      status = checkStroke(strokes[ink.size()], pen);
      if (status.empty()) {
        ink.push_back(pen);
        status = ink.size() == strokes.size() ? "Complete!" : "Good stroke";
      }
    }
    pen.clear();
  }
  void render(Canvas &c, const vector<Stroke> &s, uint32_t accent) {
    c.box(left - 4, top - 4, side + 8, side + 8, cardStyle(false));
    auto scale = [](Point p) {
      return Point{left + side * p.x / 1024, top + side * p.y / 1024};
    };
    for (int i = 12; i < side - 10; i += 13) {
      c.fill(c.U(left + i), c.U(top + side / 2), c.U(7), c.U(1), C_RULE);
      c.fill(c.U(left + side / 2), c.U(top + i), c.U(1), c.U(7), C_RULE);
    }
    auto draw = [&](const Stroke &curve, int radius, uint32_t color,
                    double portion = 1.) {
      double leftToDraw = lengthOf(curve) * portion;
      for (size_t i = 1; i < curve.size() && leftToDraw > 0; i++) {
        double d = distanceOf(curve[i - 1], curve[i]);
        auto end = d <= leftToDraw ? curve[i]
                                   : along(curve, lengthOf(curve) * portion);
        segment(c, scale(curve[i - 1]), scale(end), radius, color);
        leftToDraw -= d;
      }
    };
    if (guide || animation)
      for (auto &curve : s)
        draw(curve, 6, C_RULE);
    if (animation) {
      double step = (nowMs() - animation) / 660.;
      for (size_t i = 0; i < s.size() && i < step; i++)
        draw(s[i], 6, accent, min(1., step - i));
      if (step >= s.size() + .8)
        animation = 0;
      return;
    }
    if (ink.size() < s.size() && guide) {
      auto &curve = s[ink.size()];
      draw(curve, 6, C_MUTED);
      auto start = scale(curve.front());
      segment(c, start, start, 10, accent);
    }
    for (auto &curve : ink)
      draw(curve, 5, C_INK);
    draw(pen, 5, accent);
  }
};
