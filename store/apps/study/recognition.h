#pragma once
#include "mandarin.h"
// Independently normalize the origin and scale of each character, not each
// stroke. A little aspect ratio variation is allowed for finger input.
struct InkShape {
  struct Dot {
    float x, y;
  };
  vector<array<Dot, 8>> strokes;
  explicit InkShape(const vector<Stroke> &ink) {
    int left = 2000, right = -2000, top = 2000, bottom = -2000;
    for (auto &s : ink)
      for (auto p : s) {
        left = min(left, p.x);
        right = max(right, p.x);
        top = min(top, p.y);
        bottom = max(bottom, p.y);
      }
    float w = right - left, h = bottom - top, span = max(1.f, max(w, h));
    for (auto &s : ink) {
      array<Dot, 8> points;
      double length = lengthOf(s);
      for (int i = 0; i < 8; i++) {
        Point p = along(s, length * i / 7.);
        points[i] = {(p.x - (left + right) * .5f) / (.65f * span + .35f * w),
                     (p.y - (top + bottom) * .5f) / (.65f * span + .35f * h)};
      }
      strokes.push_back(points);
    }
  }
  // Align strokes in order, allowing missed dots and extra pen lifts.
  float score(const InkShape &other) const {
    constexpr float skip = .115f;
    array<float, 65> dp{};
    int n = other.strokes.size();
    for (int i = 0; i <= n; i++)
      dp[i] = i * skip;
    for (auto &a : strokes) {
      float diag = dp[0];
      dp[0] += skip;
      for (int j = 1; j <= n; j++) {
        float d = 0;
        for (int k = 0; k < 8; k++) {
          auto p = a[k], q = other.strokes[j - 1][k];
          d += (p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y);
        }
        float old = dp[j];
        dp[j] = min(diag + d / 8, min(dp[j - 1], old) + skip);
        diag = old;
      }
    }
    return dp[n] / max(strokes.size(), other.strokes.size());
  }
};
struct InkIndex {
  array<vector<pair<unsigned, InkShape>>, 65> buckets;
  vector<unsigned> rank(const vector<Stroke> &ink) {
    if (ink.empty() || ink.size() > 64)
      return {};
    InkShape sample(ink);
    vector<pair<float, unsigned>> scores;
    int n = ink.size();
    for (int count = max(1, n - 1); count <= min(64, n + 1); count++) {
      auto &items = buckets[count];
      if (items.empty())
        for (auto &[cp, s] : chinese.paths)
          if (int(s.size()) == count)
            items.emplace_back(cp, InkShape(s));
      for (auto &[cp, shape] : items)
        scores.emplace_back(sample.score(shape), cp);
    }
    int limit = min(24, int(scores.size()));
    partial_sort(scores.begin(), scores.begin() + limit, scores.end());
    vector<unsigned> out;
    for (int i = 0; i < limit; i++)
      out.push_back(scores[i].second);
    return out;
  }
};
