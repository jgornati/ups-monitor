import type { WidgetTaskHandlerProps } from 'react-native-android-widget';

import { fetchReadings } from './readings';
import { loadLink, loadReadings, saveReadings } from './storage';
import { UpsWidget } from './UpsWidget';

export async function widgetTaskHandler(props: WidgetTaskHandlerProps) {
  if (props.widgetAction === 'WIDGET_DELETED') return;

  const { width, height } = props.widgetInfo;
  const [link, saved] = await Promise.all([loadLink(), loadReadings()]);
  const render = (readings: typeof saved, note?: string) =>
    props.renderWidget(<UpsWidget readings={readings} note={note} width={width} height={height} />);

  if (!link) {
    render(null, 'Abrí la app para configurarla');
    return;
  }
  render(saved, 'Actualizando…');
  try {
    const readings = await fetchReadings(link);
    await saveReadings(readings);
    render(readings);
  } catch {
    render(saved, 'No pude actualizar. Tocá para reintentar');
  }
}
