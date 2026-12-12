'use strict'

const test = require('node:test')
const assert = require('node:assert/strict')

const {validateCommitHeader} = require('../src/validate_header')

function assertValid(header) {
    assert.deepEqual(validateCommitHeader(header), [])
}

function assertInvalid(header, expectedMessage) {
    const errors = validateCommitHeader(header)

    assert.notDeepEqual(errors, [])

    assert.ok(
        errors.some(error => error.includes(expectedMessage)),
        `Unexpected errors: ${errors.join('; ')}`
    )
}

test('accepts a single type without scope', () => {
    assertValid('feat: added convex hull')
})

test('accepts a type with multiple scopes', () => {
    assertValid(
        'feat(application & presenter & ui): added convex hull'
    )
})

test('accepts multiple type groups', () => {
    assertValid(
        'feat(application & presenter & ui) & feat(maths) & refactor(render) & test(application & presenter & ui): added convex_hull, added Vec4, refactored globe'
    )
})

test('accepts non-imperative subjects', () => {
    assertValid('feat: added convex hull')
    assertValid('feat: adding convex hull')
})

test('accepts init type with the required format', () => {
    assertValid('init: initial project setup')
    assertInvalid('init', 'Expected')
})

test('rejects unknown types', () => {
    assertInvalid(
        'feature: added convex hull',
        'Unknown commit type'
    )
})

test('rejects unknown scopes', () => {
    assertInvalid(
        'feat(applicatoin): added convex hull',
        'Unknown scope'
    )
})

test('rejects multiple scopes containing interface scopes', () => {
    assertInvalid(
        'feat(maths & domain): added Point3D',
        'Interface scopes must be used alone'
    )

    assertInvalid(
        'feat(shared_utils & ui): changed concepts',
        'Interface scopes must be used alone'
    )
})

test('allows interface scopes individually', () => {
    assertValid('feat(maths): add Point3D')
    assertValid('feat(shared_utils): add numeric concepts')
})

test('rejects malformed separators', () => {
    assertInvalid(
        'feat(app &ui): added feature',
        'separated by'
    )

    assertInvalid(
        'feat & : added feature',
        'Empty groups'
    )

    assertInvalid(
        'feat(app))): added feature',
        'Unmatched closing'
    )
})

test('rejects uppercase subject start', () => {
    assertInvalid(
        'feat: Added convex hull',
        'lowercase Latin letter'
    )
})

test('rejects non-latin letters', () => {
    assertInvalid(
        'feat: κυρτό περίβλημα',
        'only Latin letters'
    )
})

test('rejects trailing period', () => {
    assertInvalid(
        'feat: added convex hull.',
        'period'
    )
})

test('accepts exactly 127 characters', () => {
    assertValid(`feat: a${'b'.repeat(126)}`)
})

test('rejects 128 characters', () => {
    assertInvalid(
        `feat: a${'b'.repeat(127)}`,
        '127 characters'
    )
})

test('counts Unicode code points', () => {
    assertValid(`feat: a${'z'.repeat(126)}`)
})

test('allows colon inside subject', () => {
    assertValid('feat: added format: Vec4')
})
