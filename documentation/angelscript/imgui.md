---
title: Immediate Mode UI
category: UI
subcategory: ImGui
tags:
- imgui
- ui
- widgets
- immediate-mode
- debug-ui
order: 80
since: 0.1.0
stability: Stable
---

# Description
Provides immediate-mode UI widgets backed by Dear ImGui.

Call these bindings from the optional `void imgui()` script function, or from
the `DrawImGui` event. Begin and End calls must remain properly paired.


# CE::ImGui

Registration priority: `99`

## Functions
### Begin
Return type: `bool`

Signature:
```angelscript
const string& in title
```

Begins a window and returns whether its contents should be drawn; always pair it with End.

**Parameters:**

- `title`: The title value.

**Returns:**

The resulting `bool` value.

### End
Return type: `void`

Ends the current window begun by Begin.

### Text
Return type: `void`

Signature:
```angelscript
const string& in text
```

Draws unformatted text at the current cursor position.

**Parameters:**

- `text`: The text value.

### Button
Return type: `bool`

Signature:
```angelscript
const string& in label
```

Draws a button and returns true on the frame it is clicked.

**Parameters:**

- `label`: The label value.

**Returns:**

The resulting `bool` value.

### Separator
Return type: `void`

Draws a horizontal separator.

### SameLine
Return type: `void`

Places the next item on the current line.

### NewLine
Return type: `void`

Advances the cursor to a new line.

### Spacing
Return type: `void`

Adds vertical spacing between UI items.

### Dummy
Return type: `void`

Signature:
```angelscript
float width, float height
```

Adds an invisible item with the specified width and height.

**Parameters:**

- `width`: The width value.
- `height`: The height value.

### Indent
Return type: `void`

Signature:
```angelscript
float width = 0.0f
```

Increases the current indentation by the specified width.

**Parameters:**

- `width`: The width value.

### Unindent
Return type: `void`

Signature:
```angelscript
float width = 0.0f
```

Decreases the current indentation by the specified width.

**Parameters:**

- `width`: The width value.

### BeginChild
Return type: `bool`

Signature:
```angelscript
const string& in id, float width, float height
```

Begins a child region with the specified identifier and size; pair with EndChild.

**Parameters:**

- `id`: The id value.
- `width`: The width value.
- `height`: The height value.

**Returns:**

The resulting `bool` value.

### EndChild
Return type: `void`

Ends the current child region begun by BeginChild.

### CollapsingHeader
Return type: `bool`

Signature:
```angelscript
const string& in label
```

Draws a collapsible header and returns whether its contents should be displayed.

**Parameters:**

- `label`: The label value.

**Returns:**

The resulting `bool` value.

### TreeNode
Return type: `bool`

Signature:
```angelscript
const string& in label
```

Begins a tree node and returns whether it is expanded; expanded nodes should be paired with TreePop.

**Parameters:**

- `label`: The label value.

**Returns:**

The resulting `bool` value.

### TreePop
Return type: `void`

Ends the current tree node begun by TreeNode.

### Selectable
Return type: `bool`

Signature:
```angelscript
const string& in label, bool selected = false
```

Draws a selectable item and returns true when it is selected or activated.

**Parameters:**

- `label`: The label value.
- `selected`: The selected value.

**Returns:**

The resulting `bool` value.

### BeginCombo
Return type: `bool`

Signature:
```angelscript
const string& in label, const string& in preview
```

Begins a combo box and returns whether its popup contents should be drawn; pair with EndCombo.

**Parameters:**

- `label`: The label value.
- `preview`: The preview value.

**Returns:**

The resulting `bool` value.

### EndCombo
Return type: `void`

Ends the combo box begun by BeginCombo.

### TextDisabled
Return type: `void`

Signature:
```angelscript
const string& in text
```

Draws text using ImGui's disabled text styling.

**Parameters:**

- `text`: The text value.

### BulletText
Return type: `void`

Signature:
```angelscript
const string& in text
```

Draws a bullet followed by the specified text.

**Parameters:**

- `text`: The text value.

### LabelText
Return type: `void`

Signature:
```angelscript
const string& in label, const string& in text
```

Draws a label and associated text on the same line.

**Parameters:**

- `label`: The label value.
- `text`: The text value.

### OpenPopup
Return type: `void`

Signature:
```angelscript
const string& in id
```

Opens a popup identified by the specified ID.

**Parameters:**

- `id`: The id value.

### BeginPopup
Return type: `bool`

Signature:
```angelscript
const string& in id
```

Begins a popup and returns whether its contents should be drawn; pair with EndPopup when true.

**Parameters:**

- `id`: The id value.

**Returns:**

The resulting `bool` value.

### EndPopup
Return type: `void`

Ends the current popup begun by BeginPopup.

### BeginPopupModal
Return type: `bool`

Signature:
```angelscript
const string& in title
```

Begins a modal popup and returns whether its contents should be drawn; pair with EndPopup.

**Parameters:**

- `title`: The title value.

**Returns:**

The resulting `bool` value.

### BeginMenu
Return type: `bool`

Signature:
```angelscript
const string& in label
```

Begins a submenu and returns whether its contents should be drawn; pair with EndMenu.

**Parameters:**

- `label`: The label value.

**Returns:**

The resulting `bool` value.

### EndMenu
Return type: `void`

Ends the current submenu begun by BeginMenu.

### MenuItem
Return type: `bool`

Signature:
```angelscript
const string& in label
```

Draws a menu item and returns true when it is activated.

**Parameters:**

- `label`: The label value.

**Returns:**

The resulting `bool` value.

### Checkbox
Return type: `bool`

Signature:
```angelscript
const string& in label, bool checked
```

Draws a checkbox from the provided value and returns the updated checked state.

**Parameters:**

- `label`: The label value.
- `checked`: The checked value.

**Returns:**

The resulting `bool` value.

### InputInt
Return type: `int`

Signature:
```angelscript
const string& in label, int value
```

Draws an integer input field from the provided value and returns the updated value.

**Parameters:**

- `label`: The label value.
- `value`: The value value.

**Returns:**

The resulting `int` value.

### InputFloat
Return type: `float`

Signature:
```angelscript
const string& in label, float value
```

Draws a float input field from the provided value and returns the updated value.

**Parameters:**

- `label`: The label value.
- `value`: The value value.

**Returns:**

The resulting `float` value.

### SliderInt
Return type: `int`

Signature:
```angelscript
const string& in label, int value, int min, int max
```

Draws an integer slider clamped to [min, max] and returns the updated value.

**Parameters:**

- `label`: The label value.
- `value`: The value value.
- `min`: The min value.
- `max`: The max value.

**Returns:**

The resulting `int` value.

### SliderFloat
Return type: `float`

Signature:
```angelscript
const string& in label, float value, float min, float max
```

Draws a float slider clamped to [min, max] and returns the updated value.

**Parameters:**

- `label`: The label value.
- `value`: The value value.
- `min`: The min value.
- `max`: The max value.

**Returns:**

The resulting `float` value.

### DragInt
Return type: `int`

Signature:
```angelscript
const string& in label, int value, float speed = 1.0f, int min = 0, int max = 0
```

Draws a draggable integer field and returns the updated value; min >= max means unbounded.

**Parameters:**

- `label`: The label value.
- `value`: The value value.
- `speed`: The speed value.
- `min`: The min value.
- `max`: The max value.

**Returns:**

The resulting `int` value.

### DragFloat
Return type: `float`

Signature:
```angelscript
const string& in label, float value, float speed = 1.0f, float min = 0.0f, float max = 0.0f
```

Draws a draggable float field and returns the updated value; min >= max means unbounded.

**Parameters:**

- `label`: The label value.
- `value`: The value value.
- `speed`: The speed value.
- `min`: The min value.
- `max`: The max value.

**Returns:**

The resulting `float` value.

### InputFloat2
Return type: `bool`

Signature:
```angelscript
const string& in label, float x, float y, float &out outX, float &out outY
```

Draws a two-component float input; writes the edited values to outX and outY and returns true when changed.

**Parameters:**

- `label`: The label value.
- `x`: The x value.
- `y`: The y value.
- `outX`: The out x value.
- `outY`: The out y value.

**Returns:**

The resulting `bool` value.

### InputFloat3
Return type: `bool`

Signature:
```angelscript
const string& in label, float x, float y, float z, float &out outX, float &out outY, float &out outZ
```

Draws a three-component float input; writes the edited values to outX, outY and outZ and returns true when changed.

**Parameters:**

- `label`: The label value.
- `x`: The x value.
- `y`: The y value.
- `z`: The z value.
- `outX`: The out x value.
- `outY`: The out y value.
- `outZ`: The out z value.

**Returns:**

The resulting `bool` value.

### DragFloat2
Return type: `bool`

Signature:
```angelscript
const string& in label, float x, float y, float &out outX, float &out outY, float speed = 1.0f, float min = 0.0f, float max = 0.0f
```

Draws a draggable two-component float field; writes the edited values to outX and outY and returns true when changed.

**Parameters:**

- `label`: The label value.
- `x`: The x value.
- `y`: The y value.
- `outX`: The out x value.
- `outY`: The out y value.
- `speed`: The speed value.
- `min`: The min value.
- `max`: The max value.

**Returns:**

The resulting `bool` value.

### DragFloat3
Return type: `bool`

Signature:
```angelscript
const string& in label, float x, float y, float z, float &out outX, float &out outY, float &out outZ, float speed = 1.0f, float min = 0.0f, float max = 0.0f
```

Draws a draggable three-component float field; writes the edited values to outX, outY and outZ and returns true when changed.

**Parameters:**

- `label`: The label value.
- `x`: The x value.
- `y`: The y value.
- `z`: The z value.
- `outX`: The out x value.
- `outY`: The out y value.
- `outZ`: The out z value.
- `speed`: The speed value.
- `min`: The min value.
- `max`: The max value.

**Returns:**

The resulting `bool` value.

### SliderFloat2
Return type: `bool`

Signature:
```angelscript
const string& in label, float x, float y, float &out outX, float &out outY, float min, float max
```

Draws a two-component float slider clamped to [min, max]; writes the edited values to outX and outY and returns true when changed.

**Parameters:**

- `label`: The label value.
- `x`: The x value.
- `y`: The y value.
- `outX`: The out x value.
- `outY`: The out y value.
- `min`: The min value.
- `max`: The max value.

**Returns:**

The resulting `bool` value.

### SliderFloat3
Return type: `bool`

Signature:
```angelscript
const string& in label, float x, float y, float z, float &out outX, float &out outY, float &out outZ, float min, float max
```

Draws a three-component float slider clamped to [min, max]; writes the edited values to outX, outY and outZ and returns true when changed.

**Parameters:**

- `label`: The label value.
- `x`: The x value.
- `y`: The y value.
- `z`: The z value.
- `outX`: The out x value.
- `outY`: The out y value.
- `outZ`: The out z value.
- `min`: The min value.
- `max`: The max value.

**Returns:**

The resulting `bool` value.

### ColourEdit3
Return type: `Colour`

Signature:
```angelscript
const string& in label, Colour colour
```

Draws an RGB colour editor (alpha is preserved) and returns the updated colour.

**Parameters:**

- `label`: The label value.
- `colour`: The colour value.

**Returns:**

The resulting `Colour` value.

### ColourEdit4
Return type: `Colour`

Signature:
```angelscript
const string& in label, Colour colour
```

Draws an RGBA colour editor and returns the updated colour.

**Parameters:**

- `label`: The label value.
- `colour`: The colour value.

**Returns:**

The resulting `Colour` value.

### ColourPicker4
Return type: `Colour`

Signature:
```angelscript
const string& in label, Colour colour
```

Draws a full RGBA colour picker and returns the updated colour.

**Parameters:**

- `label`: The label value.
- `colour`: The colour value.

**Returns:**

The resulting `Colour` value.

### ColourButton
Return type: `bool`

Signature:
```angelscript
const string& in id, Colour colour
```

Draws a small colour swatch and returns true when clicked.

**Parameters:**

- `id`: The id value.
- `colour`: The colour value.

**Returns:**

The resulting `bool` value.
