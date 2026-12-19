# Gameand measured modal CSV format

The offline modal-calibration tools accept a strict, versioned UTF-8 CSV stream. Version 1 is identified by the first non-empty, non-comment line:

\`\`\`csv
GAMEAND_MODAL_MEASUREMENTS,1
\`\`\`

Blank lines and lines whose first non-space character is \`#\` are ignored. Records are comma-separated, unquoted fields. Leading/trailing whitespace around fields is ignored; decimal values use a period.

## Units and records

- \`SENSOR,id,x_normalized,y_normalized,weight\`
  - \`id\`: unique positive integer.
  - \`x_normalized\`, \`y_normalized\`: dimensionless plate coordinates in [0, 1].
  - \`weight\`: positive dimensionless observation weight.
- \`MODE,id,frequency_hz\`
  - \`id\`: unique positive integer.
  - \`frequency_hz\`: positive natural frequency in hertz.
- \`SHAPE,mode_id,sensor_id,normal_displacement_m\`
  - \`mode_id\`, \`sensor_id\`: IDs declared by earlier MODE and SENSOR records.
  - \`normal_displacement_m\`: signed normal displacement in metres. Its sign and overall scale may be arbitrary for MAC matching.

All SENSOR records must precede MODE records. All SENSOR and MODE definitions must precede SHAPE records. For every MODE, exactly one SHAPE record is required for every SENSOR. Sensor IDs and mode IDs must be unique; physical sensor coordinates must be distinct. A dataset needs at least two sensors and one nonzero measured mode. Unknown record types, unsupported versions, malformed numbers, duplicate/missing shapes and unknown references are rejected.

## Example

\`\`\`csv
GAMEAND_MODAL_MEASUREMENTS,1
# sensor positions are normalized to the plate rectangle
SENSOR,101,0.10,0.10,1.0
SENSOR,102,0.90,0.10,1.0
SENSOR,103,0.50,0.90,0.8
MODE,1,110.25
MODE,2,220.70
SHAPE,1,101,0.00012
SHAPE,1,102,0.00012
SHAPE,1,103,0.00031
SHAPE,2,101,-0.00008
SHAPE,2,102,0.00008
SHAPE,2,103,0.00002
\`\`\`

The importer maps SHAPE records by IDs, not by row order, and produces the observation and measured-mode vectors consumed directly by the sensor-weighted MAC comparator. CSV import does not perform material fitting, geometry fitting or acoustic acceptance; measured instrument data and an explicit calibration workflow are still required.
