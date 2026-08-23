/**
 * Input data fields for editing object properties including
 * strings, numbers, bools, and multi-choice drop-down controls.
 * @returns HTML string of the field's <input> element.
 */
function PropertyField({id, key, value, type=null, 
                        editable=true, multiline=false,
                        options=null, password=false,
                        placeholder=null, title=null}) 
{
    id ??= `${key}-field`;

    title = nonempty(title) ? `title="${title}"` : '';
    placeholder = nonempty(placeholder) ? `placeholder="${placeholder}"` : '';

    const val = exists(value) ? `value="${value}"` : "";
    const data = `data-key="${key}"`;
    const disabled = editable ? '' : 'disabled';

    if( !exists(type) ) {
      if( !exists(value) ) {
        console.error(`Could not infer type for property field '${key}' with no value`);
        return '';
      }
      type = type_string(value);
    }

    var html = '';

    if( multiline ) {
      if( is_bool(multiline) )
        multiline = 3;

      html += `<textarea id="${id}" rows=${multiline} style="width: 100%"
                ${data} ${disabled} ${title}>${value}</textarea>`;
    }
    else if( type == 'string' ) {
      if( password )
        type = 'password';
      else
        type = 'text'; // there is also a 'path' type

      // class="form-control"
      html += `
        <input id="${id}" type="${type}" style="width: 100%"
          ${val} ${placeholder} ${data} ${disabled} ${title}>`;
    }
    else if( type == 'bool' ) {
      const checked = (value == true) ? 'checked' : ''; 
      html += `
        <input id="${id}" type="checkbox" ${checked} ${data} ${disabled} ${title}></input>`;
    }
    else {
      console.warn(`Unsupported type for property field '${key}' (${type})`);
    }

    return html;
}


/**
 * Generates HTML of a label for a property control field.
 */
function PropertyLabel({id, key, label, title}) 
{
    label ??= capitalize(key);
    title = nonempty(title) ? `title="${title}"` : '';
    return `<label for="${id}" ${title}>${label}</label>`; // class="form-label" 
}


/**
 * Introspective table for editing object fields and properties.
 * Form controls for each key are built into a <table> element.
 * @returns HTML table element added as a child to the parent.
 */
function PropertyTable({id, object, schema, parent}) 
{
    parent = as_element(parent);
    id ??= exists(parent) ? `${parent.id}-table` : 'property-table';
    const id_prefix = exists(parent) ? parent.id : id;

    var html = `<table id="${id}" style="max-width: 1000px;">`;
    
    for( const key in object ) {
      let field = {
        id: `${id_prefix}-${key}`,
        key: key,
        value: object[key]
      };

      if( key in schema )
        field = Object.assign(field, schema[key]);
      
      let style = `padding-bottom: 8px; vertical-align: ${field.multiline ? 'top' : 'center'}; ${field.style}`;

      //if( 'style' in field )
      //  style = `${style} ${field.style}`;

      if( 'hidden' in field && field.hidden )
        continue;

      html += `
        <tr>
          <td style="white-space: nowrap; ${style}">
            ${PropertyLabel(field)}
          </td><td style="width: 99%; padding-left: 5px; ${style}">
            ${PropertyField(field)}
          </td>
        </tr>`;
    }

    html += '</table>';
    return htmlToNode(html, parent);
}


/**
 * Collect all the property fields and their values under an element.
 * @returns a dictionary with keys for each field
 */
function getProperties(id) {
    const parent = as_element(id);
    const inputs = parent.querySelectorAll('[data-key]');

    let fields = {};

    for( const input of inputs ) {
      const key = input.dataset.key;

      if( is_empty(key) )
        continue;

      if( input.type == 'checkbox' ) {
        fields[key] = input.checked;
      }
      else {
        fields[key] = input.value;
      }
    }

    return fields;
}


/**
 * Update the values of the property fields under an element.
 */
function setProperties(id, fields) {
    const parent = as_element(id);
    const inputs = parent.querySelectorAll('[data-key]');

    for( const input of inputs ) {
      const key = input.dataset.key;
      
      if( is_empty(key) || !(key in fields) )
        continue;

      if( input.type == 'checkbox' ) {
        input.checked = (fields[key] == true);
      }
      else {
        input.value = fields[key];
      }
    }
}

