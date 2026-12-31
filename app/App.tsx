import { StatusBar } from 'expo-status-bar';
import { useCallback, useEffect, useState } from 'react';
import {
  AppState,
  Pressable,
  RefreshControl,
  ScrollView,
  StyleSheet,
  Text,
  TextInput,
  useWindowDimensions,
  View,
} from 'react-native';
import { requestWidgetUpdate } from 'react-native-android-widget';
import { SvgXml } from 'react-native-svg';

import { chartSvg, fetchReadings, isValidLink, summarize, type Readings } from './src/readings';
import { loadLink, loadReadings, saveLink, saveReadings } from './src/storage';
import { UpsWidget, WIDGET_NAME } from './src/UpsWidget';

const REFRESH_MS = 60 * 1000;

export default function App() {
  const [ready, setReady] = useState(false);
  const [link, setLink] = useState<string | null>(null);
  const [editing, setEditing] = useState(false);

  useEffect(() => {
    loadLink().then((saved) => {
      setLink(saved);
      setReady(true);
    });
  }, []);

  if (!ready) return <View style={styles.screen} />;
  return (
    <View style={styles.screen}>
      <StatusBar style="light" />
      {link && !editing ? (
        <Dashboard link={link} onEdit={() => setEditing(true)} />
      ) : (
        <Setup
          onSave={async (value) => {
            await saveLink(value);
            setLink(value);
            setEditing(false);
          }}
        />
      )}
    </View>
  );
}

function Setup({ onSave }: { onSave: (link: string) => void }) {
  const [text, setText] = useState('');
  const link = text.trim();
  const valid = isValidLink(link);
  return (
    <ScrollView contentContainerStyle={styles.content} keyboardShouldPersistTaps="handled">
      <Text style={styles.title}>Conectar la planilla</Text>
      <Text style={styles.note}>Pegá el enlace que termina en “/exec?key=…”.</Text>
      <TextInput
        value={text}
        onChangeText={setText}
        placeholder="https://script.google.com/…"
        placeholderTextColor="#64748b"
        autoCapitalize="none"
        autoCorrect={false}
        multiline
        style={styles.input}
      />
      {link && !valid ? <Text style={styles.error}>Ese enlace no parece el de la planilla.</Text> : null}
      <Pressable
        accessibilityRole="button"
        disabled={!valid}
        onPress={() => onSave(link)}
        style={[styles.button, !valid && styles.disabled]}
      >
        <Text style={styles.buttonText}>Guardar</Text>
      </Pressable>
    </ScrollView>
  );
}

function Dashboard({ link, onEdit }: { link: string; onEdit: () => void }) {
  const [readings, setReadings] = useState<Readings | null>(null);
  const [error, setError] = useState<string | null>(null);
  const [refreshing, setRefreshing] = useState(false);
  const chartWidth = useWindowDimensions().width - 80;

  const refresh = useCallback(async () => {
    try {
      const fresh = await fetchReadings(link);
      setReadings(fresh);
      setError(null);
      await saveReadings(fresh);
      await requestWidgetUpdate({
        widgetName: WIDGET_NAME,
        renderWidget: ({ width, height }) => (
          <UpsWidget readings={fresh} width={width} height={height} />
        ),
      });
    } catch (reason) {
      setError(reason instanceof Error ? reason.message : String(reason));
    }
  }, [link]);

  useEffect(() => {
    loadReadings().then((saved) => setReadings((current) => current ?? saved));
    refresh();
    const timer = setInterval(() => {
      if (AppState.currentState === 'active') refresh();
    }, REFRESH_MS);
    const subscription = AppState.addEventListener('change', (state) => {
      if (state === 'active') refresh();
    });
    return () => {
      clearInterval(timer);
      subscription.remove();
    };
  }, [refresh]);

  const summary = readings && summarize(readings);
  return (
    <ScrollView
      contentContainerStyle={styles.content}
      refreshControl={
        <RefreshControl
          refreshing={refreshing}
          onRefresh={async () => {
            setRefreshing(true);
            await refresh();
            setRefreshing(false);
          }}
        />
      }
    >
      <Text style={styles.title}>UPS</Text>
      {readings && summary ? (
        <>
          <Text style={[styles.temperature, { color: summary.color }]}>{summary.celsius} °C</Text>
          <Text style={styles.note}>
            {summary.stale
              ? `Sin datos nuevos desde ${summary.clock}. Revisá la placa.`
              : `Último dato: ${summary.clock}`}
          </Text>
          <View style={styles.card}>
            <SvgXml xml={chartSvg(readings.points, chartWidth, 160, summary.color)} />
            <Text style={styles.note}>
              Últimas 6 h · mín {summary.min} · máx {summary.max}
            </Text>
          </View>
        </>
      ) : (
        <Text style={styles.note}>{error ? 'Todavía no hay datos.' : 'Cargando…'}</Text>
      )}
      {error ? <Text style={styles.error}>No pude actualizar: {error}</Text> : null}
      <Pressable accessibilityRole="button" onPress={onEdit} style={styles.link}>
        <Text style={styles.linkText}>Cambiar enlace</Text>
      </Pressable>
    </ScrollView>
  );
}

const styles = StyleSheet.create({
  screen: { flex: 1, backgroundColor: '#0f172a' },
  content: { padding: 24, paddingTop: 72, gap: 12 },
  title: { color: '#e2e8f0', fontSize: 22, fontWeight: '600' },
  temperature: { fontSize: 72, fontWeight: '700' },
  note: { color: '#cbd5e1', fontSize: 15 },
  error: { color: '#fca5a5', fontSize: 15 },
  card: { backgroundColor: '#1e293b', borderRadius: 16, padding: 16, gap: 12, marginTop: 12 },
  input: {
    color: '#e2e8f0',
    backgroundColor: '#1e293b',
    borderRadius: 12,
    padding: 14,
    minHeight: 110,
    textAlignVertical: 'top',
    fontSize: 15,
  },
  button: { backgroundColor: '#4ade80', borderRadius: 12, padding: 16, alignItems: 'center' },
  disabled: { opacity: 0.4 },
  buttonText: { color: '#0f172a', fontSize: 16, fontWeight: '700' },
  link: { paddingVertical: 14 },
  linkText: { color: '#93c5fd', fontSize: 15 },
});
