export function buildKeys(size, createKey) {
    if (!validSize(size)) {
        throw new RangeError("Key layout dimensions must be positive integers");
    }

    return Array.from({ length: size.columns * size.rows }, (_, index) =>
        createKey(index));
}

export function keyIndex(size, coordinates) {
    if (!validSize(size) || !coordinates ||
        !Number.isSafeInteger(coordinates.row) || coordinates.row < 0 ||
        !Number.isSafeInteger(coordinates.column) || coordinates.column < 0 ||
        coordinates.row >= size.rows || coordinates.column >= size.columns) {
        return -1;
    }

    return coordinates.row * size.columns + coordinates.column;
}

function validSize(size) {
    return Number.isSafeInteger(size.columns) && size.columns > 0 &&
        Number.isSafeInteger(size.rows) && size.rows > 0;
}
