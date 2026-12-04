#pragma once
#include "calibration_logic.h"
struct DemoStats { int median, low, high; };
inline DemoStats demoStats(int* x, int n) {
  for (int i=1;i<n;++i) { int v=x[i], j=i; while(j>0 && x[j-1]>v){x[j]=x[j-1]; --j;} x[j]=v; }
  return {x[n/2], x[(n-1)/10], x[(n-1)*9/10]};
}
inline bool demoCalibrationValid(const CalibrationSet& c, int fl,int fh,int pl,int ph,int cl,int ch,int ql,int qh) {
  if (!calibrationValid(c) || c.contact.pinch <= c.contact.rest || absoluteSpan(c.contact) < 200) return false;
  if (fl<=4 || pl<=4 || fh>=4091 || ph>=4091) return false;
  // Preserve a genuine separation between postures, including reversed flex polarity.
  if (c.flex.pinch>c.flex.rest ? pl<=fh : fl<=ph) return false;
  if (ql<=ch) return false;
  const int fs=absoluteSpan(c.flex), cs=absoluteSpan(c.contact);
  return fh-fl<=fs/2 && ph-pl<=fs/2 && ch-cl<=cs/2 && qh-ql<=cs/2;
}
inline bool demoContactSuspicious(int raw,const ChannelCalibration& ref,bool calibrated) {
  if (!adcReferenceValid(raw)) return true;
  if (!calibrated || !channelCalibrationValid(ref) || ref.pinch<=ref.rest) return railSuspicious(raw,ref,false);
  // The no-series-resistor divider can legitimately clip at the top.
  // Allow the lower rail only when calibrated near zero. Binary contact only.
  if (raw<=4) return ref.rest>100;
  return false;
}
