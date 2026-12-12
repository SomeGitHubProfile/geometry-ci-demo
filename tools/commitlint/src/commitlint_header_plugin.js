'use strict'

const {validateCommitHeader} = require('./validate_header')

module.exports = {
    rules: {
        'commit-header': parsed => {
            const errors = validateCommitHeader(parsed.header)
            return [
                errors.length === 0,
                errors.join('\n')
            ]
        }
    }
}
