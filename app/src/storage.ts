import AsyncStorage from '@react-native-async-storage/async-storage';

import type { Readings } from './readings';

const LINK = 'link';
const READINGS = 'readings';

export const loadLink = () => AsyncStorage.getItem(LINK);

export async function saveLink(link: string) {
  await AsyncStorage.removeItem(READINGS);
  await AsyncStorage.setItem(LINK, link);
}

export async function loadReadings(): Promise<Readings | null> {
  const saved = await AsyncStorage.getItem(READINGS);
  return saved ? JSON.parse(saved) : null;
}

export const saveReadings = (readings: Readings) =>
  AsyncStorage.setItem(READINGS, JSON.stringify(readings));
