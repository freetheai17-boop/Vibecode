function writeVarint(value) {
  let v = BigInt(value);
  const out = [];
  while (v >= 0x80n) {
    out.push(Number((v & 0x7fn) | 0x80n));
    v >>= 7n;
  }
  out.push(Number(v));
  return Buffer.from(out);
}

export function encoder() {
  const parts = [];
  const tag = (field, wire) => parts.push(writeVarint((field << 3) | wire));
  return {
    str(field, value) {
      if (!value) return;
      const bytes = Buffer.from(String(value), "utf8");
      tag(field, 2);
      parts.push(writeVarint(bytes.length), bytes);
    },
    strPresent(field, value) {
      const bytes = Buffer.from(String(value ?? ""), "utf8");
      tag(field, 2);
      parts.push(writeVarint(bytes.length), bytes);
    },
    int(field, value) {
      const n = Number(value || 0);
      if (!n) return;
      tag(field, 0);
      parts.push(writeVarint(n));
    },
    bool(field, value) {
      if (!value) return;
      tag(field, 0);
      parts.push(writeVarint(1));
    },
    boolPresent(field, value) {
      tag(field, 0);
      parts.push(writeVarint(value ? 1 : 0));
    },
    bytes(field, value) {
      if (!value || !value.length) return;
      const bytes = Buffer.from(value);
      tag(field, 2);
      parts.push(writeVarint(bytes.length), bytes);
    },
    msg(field, nested) {
      if (!nested || !nested.length) return;
      tag(field, 2);
      parts.push(writeVarint(nested.length), Buffer.from(nested));
    },
    finish() {
      return Buffer.concat(parts);
    },
  };
}

export function decode(buf) {
  const data = Buffer.from(buf || []);
  const fields = new Map();
  let i = 0;
  const varint = () => {
    let shift = 0n;
    let result = 0n;
    while (i < data.length) {
      const b = data[i++];
      result |= BigInt(b & 0x7f) << shift;
      if ((b & 0x80) === 0) return result;
      shift += 7n;
    }
    return result;
  };
  while (i < data.length) {
    const key = Number(varint());
    const field = key >>> 3;
    const wire = key & 7;
    let value;
    if (wire === 0) value = { varint: varint() };
    else if (wire === 2) {
      const len = Number(varint());
      value = { bytes: data.subarray(i, i + len) };
      i += len;
    } else if (wire === 1) i += 8;
    else if (wire === 5) i += 4;
    else break;
    if (!fields.has(field)) fields.set(field, []);
    if (value) fields.get(field).push(value);
  }
  return fields;
}

export function str(fields, n) {
  const item = fields.get(n)?.[0];
  return item?.bytes ? item.bytes.toString("utf8") : "";
}

export function num(fields, n) {
  const item = fields.get(n)?.[0];
  return item?.varint != null ? Number(item.varint) : 0;
}

export function flag(fields, n) {
  return num(fields, n) === 1;
}

export function has(fields, n) {
  return fields.has(n);
}

export function allStr(fields, n) {
  return (fields.get(n) || []).map((item) => item.bytes.toString("utf8"));
}

export function raw(fields, n) {
  return fields.get(n)?.[0]?.bytes || Buffer.alloc(0);
}
