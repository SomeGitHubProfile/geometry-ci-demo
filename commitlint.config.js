'use strict'

const header_plugin = require('./tools/commitlint/src/commitlint_header_plugin')

module.exports = {
    plugins: [header_plugin],
    rules: {
        'commit-header': [2, 'always']
    },
    defaultIgnores: true
}
