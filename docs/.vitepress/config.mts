import { defineConfig } from 'vitepress'

export default defineConfig({
  title: 'NppMobileSync',
  description: 'Two-way folder sync between Notepad++ and your phone — iPhone or Android.',
  // project-path URL until the custom subdomain attaches — flip to
  // '/' when the CNAME goes live (Pages serves whichever is configured)
  base: '/npp-mobile-sync/',
  cleanUrls: true,

  themeConfig: {
    nav: [
      { text: 'Guide', link: '/guide/getting-started' },
      { text: 'Transports', link: '/transports/' },
      { text: 'Development', link: '/development' },
      { text: 'v1.0.0', link: 'https://github.com/B-2Me/npp-mobile-sync/releases/latest' },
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
      pattern: 'https://github.com/B-2Me/npp-mobile-sync/edit/main/website/:path',
      text: 'Edit this page on GitHub',
    },
    search: { provider: 'local' },
    footer: {
      message: 'GPL-2.0 — built on the official Notepad++ plugin template',
      copyright: 'B-2Me',
    },
  },
})
