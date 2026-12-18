import { defineConfig } from 'vitepress'

// project-path URL until the custom subdomain attaches — flip to
// '/' when the CNAME goes live (Pages serves whichever is configured)
const BASE = '/npp-mobile-sync/'

export default defineConfig({
  title: 'NppMobileSync',
  description: 'Two-way folder sync between Notepad++ and your phone — iPhone or Android.',
  base: BASE,
  cleanUrls: true,
  lastUpdated: true,

  head: [
    ['link', { rel: 'icon', type: 'image/svg+xml', href: `${BASE}logo.svg` }],
    ['meta', { name: 'theme-color', content: '#14b8a6' }],
    ['meta', { property: 'og:title', content: 'NppMobileSync' }],
    ['meta', { property: 'og:description', content: 'Two-way folder sync between Notepad++ and your phone — iPhone or Android. No accounts, no servers, just a folder.' }],
    ['meta', { property: 'og:type', content: 'website' }],
  ],

  themeConfig: {
    logo: { src: '/logo.svg', alt: 'NppMobileSync' },
    nav: [
      { text: 'Guide', link: '/guide/getting-started' },
      { text: 'Transports', link: '/transports/' },
      { text: 'Development', link: '/development' },
      { text: 'v1.0.1', link: 'https://github.com/B-2Me/npp-mobile-sync/releases/latest' },
      { text: 'Sponsor', link: 'https://buymeacoffee.com/nathan_' },
    ],
    sidebar: [
      {
        text: 'Guide',
        items: [
          { text: 'Getting started', link: '/guide/getting-started' },
          { text: 'Configuration', link: '/guide/configuration' },
          { text: 'Features', link: '/guide/features' },
          { text: 'Troubleshooting', link: '/guide/troubleshooting' },
        ],
      },
      {
        text: 'Transports',
        items: [
          { text: 'Overview', link: '/transports/' },
          { text: 'Syncthing', link: '/transports/syncthing' },
          { text: 'SMB share', link: '/transports/smb' },
          { text: 'iCloud Drive', link: '/transports/icloud' },
          { text: 'Git', link: '/transports/git' },
          { text: 'WebDAV', link: '/transports/webdav' },
        ],
      },
      {
        text: 'Project',
        items: [
          { text: 'Development', link: '/development' },
          { text: 'Plugins Admin submission', link: '/publishing' },
        ],
      },
    ],
    socialLinks: [
      { icon: 'github', link: 'https://github.com/B-2Me/npp-mobile-sync' },
    ],
    editLink: {
      pattern: 'https://github.com/B-2Me/npp-mobile-sync/edit/main/docs/:path',
      text: 'Edit this page on GitHub',
    },
    search: { provider: 'local' },
    footer: {
      message: 'GPL-2.0 — built on the official Notepad++ plugin template · <a href="https://buymeacoffee.com/nathan_">Buy me a coffee</a>',
      copyright: 'B-2Me',
    },
  },
})
