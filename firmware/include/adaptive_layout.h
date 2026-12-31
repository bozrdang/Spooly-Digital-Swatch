#pragma once
// Equal-card geometry for the selected printer's 1..9 slots.
namespace adaptive_layout {
constexpr int maxSlots = 9;
constexpr int gap = 8;
struct Rect { int x,y,w,h; };
inline Rect bounds(int count, int index, int width, int height) {
  if(count < 1 || count > maxSlots || index < 0 || index >= count || width <= 0 || height <= 0) return {};
  const int rows = count <= 4 ? 1 : 2;
  const int cols = rows == 1 ? count : (count+1)/2;
  const int top = rows == 1 ? count : count-cols;
  const int row = index < top ? 0 : 1;
  const int inRow = row == 0 ? top : cols;
  const int col = row == 0 ? index : index-top;
  int w = (width-(cols-1)*gap)/cols;
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  constexpr int maxW=460,maxH=400;
#else
  constexpr int maxW=360,maxH=320;
#endif
  if(w > maxW) w = maxW;
  int h = (height-(rows-1)*gap)/rows;
  if(h > maxH) h = maxH;
  return {(width-(inRow*w+(inRow-1)*gap))/2 + col*(w+gap),
          (height-(rows*h+(rows-1)*gap))/2 + row*(h+gap), w,h};
}
}
