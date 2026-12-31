import { FlexWidget, SvgWidget, TextWidget } from 'react-native-android-widget';

import { chartSvg, summarize, type Readings } from './readings';

export const WIDGET_NAME = 'Ups';

type Props = { readings: Readings | null; note?: string; width: number; height: number };

export function UpsWidget({ readings, note, width, height }: Props) {
  const summary = readings && summarize(readings);
  const chartHeight = Math.round(height - 92);
  return (
    <FlexWidget
      clickAction="REFRESH"
      style={{
        width: 'match_parent',
        height: 'match_parent',
        padding: 12,
        borderRadius: 20,
        backgroundColor: '#0f172a',
        justifyContent: 'center',
      }}
    >
      <TextWidget
        text={summary ? `${summary.celsius} °C` : 'UPS'}
        maxLines={1}
        style={{ fontSize: 30, fontWeight: 'bold', color: summary?.color ?? '#e2e8f0' }}
      />
      <TextWidget
        text={note ?? (summary?.stale ? `Sin datos desde ${summary.clock}` : `UPS · ${summary?.clock}`)}
        maxLines={2}
        style={{ fontSize: 12, color: '#cbd5e1' }}
      />
      {readings && summary && chartHeight >= 24 ? (
        <SvgWidget
          svg={chartSvg(readings.points, Math.round(width - 24), chartHeight, summary.color)}
          style={{ width: Math.round(width - 24), height: chartHeight, marginTop: 8 }}
        />
      ) : null}
    </FlexWidget>
  );
}
