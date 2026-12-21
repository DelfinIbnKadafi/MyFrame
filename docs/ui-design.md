# UI Design

## Visual direction

MyFrame combines two monitoring patterns:

- MSI Afterburner-inspired sensor presentation: compact labels, prominent values, and historical graphs.
- RivaTuner-inspired in-game overlay: unobtrusive, readable, and configurable placement.

This is a visual direction, not a request to copy proprietary assets or branding.

## Layout modes

### Compact overlay

For games and fullscreen applications. Displays selected high-priority metrics such as FPS, frametime, CPU, GPU, and RAM.

### Detailed overlay

A denser overlay with additional clocks, temperatures, and optional graphs. A separate dashboard is outside the initial scope.

## Components

- `text`: labels and metric values
- `sensor_row`: aligned name/value/unit
- `meter`: utilization bar
- `graph`: short historical series
- `separator`: grouping and visual hierarchy

## Interaction

- `Alt + Shift + S`: toggle visibility
- Configurable position and opacity
- Optional click-through behavior
- Configurable metric visibility

Use high-contrast text, consistent units, restrained accent colors, and minimal animation.
