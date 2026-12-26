export interface KeyLayout {
    columns: number;
    rows: number;
}

export function buildKeys<T>(size: KeyLayout, createKey: (index: number) => T): T[];
export function keyIndex(
    size: KeyLayout,
    coordinates?: { row: number; column: number },
): number;
